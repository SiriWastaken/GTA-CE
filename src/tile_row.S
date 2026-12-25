/* Tile drawing in assembly, because graphx took 25 of the 33 ms in a frame.
 *
 * graphx spends about 19 bytes of code per 16-pixel line, and every byte costs
 * 4 cycles to fetch from RAM. Here a line takes 7 bytes. SP holds the distance
 * to the next screen line, since "add hl,sp" is a single byte. That is only
 * safe with interrupts off. */

	.assume	adl=1

	.equ	LCD_WIDTH, 320
	.equ	TILE, 16

	.section	.text._tile_row,"ax",@progbits
	.global	_tile_row
	.type	_tile_row, @function
_tile_row:
	di
	push	ix
	ld	iy, 0
	add	iy, sp
	ld	(.Lrow_sp), sp
	; 6 dst, 9 map, 12 count, 15 first_line, 18 lines
	ld	a, (iy + 15)
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	ld	(.Lrow_skip), a
	; enter the unrolled lines so that only the wanted number run
	ld	bc, 0
	ld	a, TILE
	sub	a, (iy + 18)
	ld	c, a
	ld	b, .Lline_end - .Lline
	mlt	bc
	ld	hl, .Lline
	add	hl, bc
	ld	(.Lrow_entry), hl
	ld	a, (iy + 12)
	ld	ix, (iy + 6)
	ld	iy, (iy + 9)
	ld	bc, 0
	ld	sp, LCD_WIDTH - TILE
.Lnext_tile:
	ld	hl, 0				; hl = tile * 256 + first_line * 16
	.equ	.Lrow_skip, . - 3
	ld	h, (iy + 0)
	inc	iy
	ld	de, _tileset_data
	add	hl, de
	lea	de, ix + 0
	lea	ix, ix + TILE
	jp	0
	.equ	.Lrow_entry, . - 3
.Lline:
	ld	c, TILE				; the rest of bc is zero after ldir
	ldir
	ex	de, hl
	add	hl, sp
	ex	de, hl
.Lline_end:
	.rept	TILE - 1
	ld	c, TILE
	ldir
	ex	de, hl
	add	hl, sp
	ex	de, hl
	.endr
	dec	a
	jp	nz, .Lnext_tile
	ld	sp, 0
	.equ	.Lrow_sp, . - 3
	pop	ix
	ret

	.section	.text._tile_right_part,"ax",@progbits
	.global	_tile_right_part
	.type	_tile_right_part, @function
_tile_right_part:
	di
	ld	iy, 0
	add	iy, sp
	ld	(.Lpart_sp), sp
	; 3 dst, 6 tile, 9 width, 12 first_line, 15 lines
	ld	hl, 0
	ld	h, (iy + 6)
	ld	a, (iy + 12)
	add	a, a
	add	a, a
	add	a, a
	add	a, a
	add	a, TILE
	sub	a, (iy + 9)
	ld	l, a
	ld	de, _tileset_data
	add	hl, de
	ld	a, TILE
	sub	a, (iy + 9)
	ld	bc, 0
	ld	c, a				; pixels to skip in the tile
	push	hl
	ld	hl, LCD_WIDTH - TILE
	add	hl, bc
	ld	(.Lpart_stride), hl
	pop	hl
	ld	(.Lpart_skip), a
	ld	a, (iy + 9)
	ld	(.Lpart_width), a
	ld	a, (iy + 15)
	ld	de, (iy + 3)
	ld	sp, 0
	.equ	.Lpart_stride, . - 3
.Lpart_line:
	ld	c, 0
	.equ	.Lpart_width, . - 1
	ldir
	ld	c, 0
	.equ	.Lpart_skip, . - 1
	add	hl, bc
	ex	de, hl
	add	hl, sp
	ex	de, hl
	dec	a
	jr	nz, .Lpart_line
	ld	sp, 0
	.equ	.Lpart_sp, . - 3
	ret

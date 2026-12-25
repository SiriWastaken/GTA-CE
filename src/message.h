#ifndef MESSAGE_H
#define MESSAGE_H

/* Shows a line of text at the top of the screen for a few seconds. The text is
 * not copied. */
void message_show(const char *text);

void message_step(void);

/* The text to draw now, or NULL */
const char *message_get(void);

#endif

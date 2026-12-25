/* The toolchain's assert does nothing in a release build. */
#undef assert
void failed(int line);
#define assert(ok) ((ok) ? (void)0 : failed(__LINE__))

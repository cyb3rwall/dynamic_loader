#ifndef LIBSHARED_H
#define LIBSHARED_H

const char *foo_exported();
const char *bar_exported();

const char *foo_imported(void);
const char *bar_imported(void);


#endif // LIBSHARED_H

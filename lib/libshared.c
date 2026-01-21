#include <stdio.h>
#include "libshared.h"
#include "utils.h"

extern const char *foo(void);
extern const char *bar(void);

const char *foo_imported()
{
    return foo();
}

const char *bar_imported()
{
    return bar();
}

const char *foo_exported()
{
    return " I'm foo_exported";
}

const char *bar_exported()
{
    return "I'm bar_exported";
}

sym_to_export not_foo_and_bar = {.foo = foo_exported, .bar = bar_exported};
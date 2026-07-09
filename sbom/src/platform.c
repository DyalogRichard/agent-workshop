#include "platform.h"

#include <string.h>

int platform_match(const char *qual, char dcode)
{
    if (qual == NULL)
        return 1;
    if (dcode == '\0')
        return 1;
    return strchr(qual, dcode) != NULL && dcode != '\0';
}

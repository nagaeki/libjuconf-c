#include <juconf/result.h>

#if defined(JSON_C_VERSION)
#error "juconf/result.h must not expose json-c in declaration-only mode"
#endif

juconf_status
juconf_declaration_result_status(void)
{
    return JUCONF_STATUS_OK;
}

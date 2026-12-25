#include "P_1_1_FirmVersion.h"
#include "product/iid/IID.h"
#include <tinycore/json_value.h>
#include <tinyspec/typedef/device/property/constraint/value_range.h>
#include <tinyspec/typedef/device/property/constraint/value_list.h>

Property * P_1_1_FirmVersion(void)
{
    Property *thiz = NULL;

    do
    {
        thiz = Property_NewInstance(IID_1_1_FirmVersion, "gb-t-46456", "firm-version", 0x00000005, NULL, FORMAT_STRING, ACCESS_READ, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}

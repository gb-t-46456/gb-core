#include "P_3_1_ErrList.h"
#include "product/iid/IID.h"
#include <tinycore/json_value.h>
#include <tinyspec/typedef/device/property/constraint/value_range.h>
#include <tinyspec/typedef/device/property/constraint/value_list.h>

Property * P_3_1_ErrList(void)
{
    Property *thiz = NULL;

    do
    {
        thiz = Property_NewInstance(IID_3_1_ErrList, "gb-t-46456", "err-list", 0x00003978, NULL, FORMAT_UINT16, ACCESS_RN, NULL);
        if (thiz == NULL)
        {
            break;
        }

    } while (false);

    return thiz;
}

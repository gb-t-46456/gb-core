#include "S_2_Curtain_doInvoke.h"
#include "product/iid/IID.h"
#include <tinyspec/typedef/product/product.h>
#include <tinyspec/typedef/status/iot_status.h>

#include "actions/A_2_1_CurtainControl_doInvoke.h"
#include "actions/A_2_2_ClearTravel_doInvoke.h"
#include "actions/A_2_3_AdjustTravel_doInvoke.h"
#include "actions/A_2_4_JogControl_doInvoke.h"

void S_2_Curtain_doInvoke(ActionOperation *o, Product *product)
{
    switch (o->aid.iid)
    {
        case IID_2_1_CurtainControl:
            A_2_1_CurtainControl_doInvoke(o, product);
            break;

        case IID_2_2_ClearTravel:
            A_2_2_ClearTravel_doInvoke(o, product);
            break;

        case IID_2_3_AdjustTravel:
            A_2_3_AdjustTravel_doInvoke(o, product);
            break;

        case IID_2_4_JogControl:
            A_2_4_JogControl_doInvoke(o, product);
            break;

        default:
            o->status = IOT_STATUS_ACTION_NOT_FOUND;
            break;
    }
}

#include "S_2_Curtain_doInvoke.h"
#include "product/iid/IID.h"
#include <gbcore/model/product/gb_product.h>
#include <gbcore/model/device/gb_status.h>

#include "actions/A_2_1_CurtainControl_doInvoke.h"
#include "actions/A_2_2_ClearTravel_doInvoke.h"
#include "actions/A_2_3_AdjustTravel_doInvoke.h"
#include "actions/A_2_4_JogControl_doInvoke.h"

void S_2_Curtain_doInvoke(GbActionOperation *o, GbProduct *product)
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
            o->status = GB_MODEL_STATUS_ACTION_NOT_FOUND;
            break;
    }
}

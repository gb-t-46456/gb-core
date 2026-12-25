/*
 * gb-core model - device framework for xiot
 *
 * Copyright (c) 2017-2020 jxfengzi@gmail.com
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/string/gb_str_split.h>
#include <gbcore/base/portable/gb_snprintf.h>
#include <gbcore/model/xid/gb_xid3_codec.h>

GbRet GbXid3_FromString(GbXid3 *xid, const char *string)
{
    GbRet ret = GB_BASE_RET_OK;
    uint32_t count = 0;
    char group[3][128];
    char *p = NULL;

    do
    {
        memset(group, 0, 3 * 128);

        count = gb_str_split(string, ".", group, 3);
        if (count != 3)
        {
            ret = GB_BASE_RET_E_PARAM_INVALID;
            break;
        }

        strncpy(xid->did, group[0], GB_MODEL_DEVICE_ID_LENGTH);
        xid->siid = (uint16_t) strtol(group[1], &p, 10);
        xid->iid = (uint16_t) strtol(group[2], &p, 10);
    } while (false);

    return ret;
}

void GbXid3_ToString(char string[GB_MODEL_XID_LENGTH], GbXid3 *xid)
{
    memset(string, 0, GB_MODEL_XID_LENGTH);
    gb_snprintf(string, GB_MODEL_XID_LENGTH, "%s.%d.%d", xid->did, xid->siid, xid->iid);
}

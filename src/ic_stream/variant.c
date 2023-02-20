/*
 * VARIANT
 *
 * Copyright 1998 Jean-Claude Cote
 * Copyright 2003 Jon Griffiths
 * Copyright 2005 Daniel Remenak
 * Copyright 2006 Google (Benjamin Arai)
 *
 * The algorithm for conversion from Julian days to day/month/year is based on
 * that devised by Henry Fliegel, as implemented in PostgreSQL, which is
 * Copyright 1994-7 Regents of the University of California
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
 */

#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

// 本单元
#include "variant.h"

// 本模块
#include "ic_common.h"

static int LsfVariant_validation_type(LsfVariant* self){
    return VARIANT_ERROR_NO_ERROR;
}

void LsfVariant_init(LsfVariant* self){
    memset(self, 0, sizeof(LsfVariant));
}

void LsfVariant_clear(LsfVariant* self){
    ;
}

int LsfVariant_copy(LsfVariant* dst, LsfVariant* src){
    return VARIANT_ERROR_NO_ERROR;
}

int LsfVariantClass_marshal(LsfVariant *self, uint8_t *buf, size_t max_size, size_t *out_size){
    int32_t res = VARIANT_ERROR_NO_ERROR;
    res = LsfVariant_validation_type(self);

    if (res != VARIANT_ERROR_NO_ERROR){
        return res;
    }

    // 写死type=uint32, 暂时只处理这种.

    uint8_t *p_buf = buf;
    uint32_t outsize = 0;
    // outsize += sizeof(self->variant_type);

    switch (self->variant_type) {
    case type_uint:
        outsize += sizeof(UIntType);
        if (outsize > max_size){
            return VARIANT_ERROR_MEM_INSUFF;
        }

        // write_u32(p_buf, self->variant_type);
        // p_buf += sizeof(self->variant_type);

        write_u32((uint8_t *)p_buf, self->u.uiVal);

        break;

    default:
        return VARIANT_ERROR_TYPE_UNSUP;
    }

    *out_size = outsize;

    return res;
}

int LsfVariantClass_unmarshal(LsfVariant *self, uint8_t *buf, size_t buf_size, size_t *out_size){
    int32_t res = VARIANT_ERROR_NO_ERROR;
    res = LsfVariant_validation_type(self);

    if (res != VARIANT_ERROR_NO_ERROR){
        return res;
    }

    uint32_t type = type_unknown;
    uint8_t *p_buf = buf;

    // 写死type=uint32, 暂时只处理这种.
    type = type_uint;
    // 读取类型
    // type = read_u32(p_buf);
    // p_buf += sizeof(self->variant_type);
    // buf_size -= sizeof(self->variant_type);

    self->variant_type = type;

    switch(type){
    case type_uint:
        if (buf_size < sizeof(UIntType)){
            return VARIANT_ERROR_MEM_INSUFF;
        }

        self->u.uiVal = read_u32(p_buf);

        // out_size: 实际用掉的size
        *out_size = 4;

        break;
    default:
        return VARIANT_ERROR_TYPE_UNSUP;
    }

    return res;
}

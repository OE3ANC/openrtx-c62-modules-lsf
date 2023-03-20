/*
 *  Created on: Jan 26, 2019
 *      Author: Mrain
 */

#ifndef _APP_UTILS_H_
#define _APP_UTILS_H_

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define APP_ASSERT(a) \
    if ((a) != true) { \
        CLOGD("ASSERT: %s", __func__); \
        while(1); \
    }


#endif /* _APP_UTILS_H_ */

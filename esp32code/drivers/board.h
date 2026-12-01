#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    COYOPEDAL_UI_USB_UNMOUNTED = 0,
    COYOPEDAL_UI_USB_MOUNTED,
    COYOPEDAL_UI_USB_STREAMING,
    COYOPEDAL_UI_USB_SUSPENDED,
} coyopedal_ui_usb_t;



#ifdef __cplusplus
}
#endif

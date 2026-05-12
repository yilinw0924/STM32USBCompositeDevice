/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : App/usbd_desc.c
  * @version        : v2.0_Cube
  * @brief          : This file implements the USB device descriptors.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_conf.h"

/* USER CODE BEGIN INCLUDE */

/* USER CODE END INCLUDE */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define USBD_VID                  0x0483
#define USBD_LANGID_STRING        0x0409U
#define USBD_MANUFACTURER_STRING  "STMicroelectronics"
#define USBD_PID_FS               0x5710
#define USBD_PRODUCT_STRING_FS    "Adapter"
#define USBD_CONFIGURATION_STRING_FS "CDC Config"
#define USBD_INTERFACE_STRING_FS  "CDC Interface"

#define HID_JOYSTICK_DESC_LEN		0x1DU
/* USER CODE BEGIN PRIVATE_DEFINES */

/* USER CODE END PRIVATE_DEFINES */

/* Private function prototypes -----------------------------------------------*/
static void     Get_SerialNum(void);
static void     IntToUnicode(uint32_t value, uint8_t * pbuf, uint8_t len);

/* Exported descriptor function prototypes for core (FS) */
uint8_t *USBD_DeviceDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_LangIDStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_ManufacturerStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_ProductStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_SerialStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
//uint8_t *USBD_Composite_CfgDesc_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_ConfigStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_InterfaceStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t *USBD_HID_ReportDesc_FS(uint16_t *length);

/* USB descriptor "vtable" used by the stack */
USBD_DescriptorsTypeDef FS_Desc =
{
  USBD_DeviceDescriptor_FS,
  USBD_LangIDStrDescriptor_FS,
  USBD_ManufacturerStrDescriptor_FS,
  USBD_ProductStrDescriptor_FS,
  USBD_SerialStrDescriptor_FS,
//  USBD_Composite_CfgDesc_FS,
  USBD_ConfigStrDescriptor_FS,
  USBD_InterfaceStrDescriptor_FS
};

/* Private variables ---------------------------------------------------------*/

/* Device descriptor (composite device: defined per-interface) */
__ALIGN_BEGIN uint8_t USBD_DeviceDescriptor[] __ALIGN_END =
{
  18,                       /* bLength */
  USB_DESC_TYPE_DEVICE,     /* bDescriptorType */
  0x00, 0x02,               /* bcdUSB 2.00 */
  0x00,                     /* bDeviceClass: 0 -> defined at interface level (composite) */
  0x00,                     /* bDeviceSubClass */
  0x00,                     /* bDeviceProtocol */
  USB_MAX_EP0_SIZE,         /* bMaxPacketSize */
  LOBYTE(USBD_VID), HIBYTE(USBD_VID),
  LOBYTE(USBD_PID_FS), HIBYTE(USBD_PID_FS),
  0x00, 0x02,               /* bcdDevice rel. 2.00 */
  1,                        /* Index of manufacturer string */
  2,                        /* Index of product string */
  3,                        /* Index of serial number string */
  1                         /* bNumConfigurations */
};

/* LangID descriptor */
__ALIGN_BEGIN uint8_t USBD_LangIDDesc[] __ALIGN_END =
{
  USB_LEN_LANGID_STR_DESC,
  USB_DESC_TYPE_STRING,
  LOBYTE(USBD_LANGID_STRING),
  HIBYTE(USBD_LANGID_STRING)
};

/* Internal buffers used to build string descriptors */
__ALIGN_BEGIN uint8_t USBD_StrDesc[USBD_MAX_STR_DESC_SIZ] __ALIGN_END;
__ALIGN_BEGIN uint8_t USBD_StringSerial[USB_SIZ_STRING_SERIAL] __ALIGN_END = {
  USB_SIZ_STRING_SERIAL,
  USB_DESC_TYPE_STRING,
};

__ALIGN_BEGIN const uint8_t hid_report_descriptor[HID_JOYSTICK_DESC_LEN] __ALIGN_END = {
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x04,        // Usage (Joystick/Game Pad)
    0xA1, 0x01,        // Collection (Application)
        0x05, 0x09,    //   Usage Page (Button)
        0x19, 0x01,    //   Usage Minimum (Button 1)
        0x29, 0x07,    //   Usage Maximum (Button 8)
        0x15, 0x00,    //   Logical Minimum (0)
        0x25, 0x01,    //   Logical Maximum (1)
        0x95, 0x07,    //   Report Count (7 buttons)
        0x75, 0x01,    //   Report Size (1 bit per button)
        0x81, 0x02,    //   Input (Data,Var,Abs)

		// Padding to make 1 byte
		0x95, 0x01,        // Report Count (1)
		0x75, 0x01,        // Report Size (1)
		0x81, 0x03,        // Input (Constant, Variable, Absolute)

    0xC0               // End Collection
};

/* Full-speed configuration descriptor for Composite device (CDC + HID).
   This matches your original content and total size 0x4A (74 bytes) */
__ALIGN_BEGIN uint8_t USBD_Composite_CfgDesc[USB_COMPOSITE_CONFIG_DESC_SIZE] __ALIGN_END = {
  /* Configuration Descriptor */
  9,                         /* bLength: Configuration Descriptor size */
  USB_DESC_TYPE_CONFIGURATION,
  0x64, 0x00,                /* wTotalLength = 100 bytes */
  0x03,                      /* bNumInterfaces: 3 (CDC control, CDC data, HID) */
  0x01,                      /* bConfigurationValue */
  0x00,                      /* iConfiguration */
  0xC0,                      /* bmAttributes: Self powered */
  0x32,                      /* bMaxPower = 100 mA */

  /* IAD for CDC (Interface Association Descriptor) */
  0x08,                      /* bLength: IAD size */
  0x0B,                      /* bDescriptorType: IAD */
  0x00,                      /* bFirstInterface */
  0x02,                      /* bInterfaceCount (CDC control + CDC data) */
  0x02,                      /* bFunctionClass: Communications and CDC Control */
  0x02,                      /* bFunctionSubClass: Abstract Control Model */
  0x01,                      /* bFunctionProtocol: Common AT commands (if any) */
  0x00,                      /* iFunction */

  /* Interface 0 — CDC Control */
  9,
  USB_DESC_TYPE_INTERFACE,
  0x00,
  0x00,
  0x01,                      /* bNumEndpoints (notification) */
  0x02,                      /* bInterfaceClass: CDC */
  0x02,                      /* bInterfaceSubClass: ACM */
  0x01,                      /* bInterfaceProtocol */
  0x00,

  /* CDC Header Functional Descriptor */
  5,
  0x24,
  0x00,
  0x10, 0x01,

  /* CDC Call Management Functional Descriptor */
  5,
  0x24,
  0x01,
  0x00, /* bmCapabilities: 0x00 no call management */
  0x01, /* bDataInterface */

  /* CDC ACM Functional Descriptor */
  4,
  0x24,
  0x02,
  0x02, /* bmCapabilities */

  /* CDC Union Functional Descriptor */
  5,
  0x24,
  0x06,
  0x00, /* bMasterInterface */
  0x01, /* bSlaveInterface0 */

  /* Endpoint: CDC Notification */
  7,
  USB_DESC_TYPE_ENDPOINT,
  0x83,                      /* EP 0x82 (IN, interrupt) */
  0x03,                      /* Interrupt */
  0x08, 0x00,                /* wMaxPacketSize = 8 */
  0x10,                      /* bInterval (device-specific) */

  /* Interface 1 — CDC Data */
  9,
  USB_DESC_TYPE_INTERFACE,
  0x01,
  0x00,
  0x02,                      /* bNumEndpoints (bulk IN/OUT) */
  0x0A,                      /* bInterfaceClass: Data */
  0x00,
  0x00,
  0x00,

  /* Endpoint: Data OUT */
  7,
  USB_DESC_TYPE_ENDPOINT,
  0x01,                      /* EP 0x01 OUT (bulk) */
  0x02,
  0x40, 0x00,                /* wMaxPacketSize = 64 */
  0x00,

  /* Endpoint: Data IN */
  7,
  USB_DESC_TYPE_ENDPOINT,
  0x82,                      /* EP 0x81 IN (bulk) */
  0x02,
  0x40, 0x00,
  0x00,

  /* Interface 2 — HID */
  9,
  USB_DESC_TYPE_INTERFACE,
  0x02,
  0x00,
  0x01,                      /* bNumEndpoints */
  0x03,                      /* bInterfaceClass: HID */
  0x00,                      /* bInterfaceSubClass */
  0x00,                      /* bInterfaceProtocol */
  0x00,                      /* iInterface */

  /* HID Descriptor */
  9,
  0x21,
  0x11, 0x01,                /* bcdHID 1.11 */
  0x00,                      /* bCountryCode */
  0x01,                      /* bNumDescriptors */
  0x22,                      /* bDescriptorType: Report */
  HID_JOYSTICK_DESC_LEN, 0x00,
//  LOBYTE(sizeof(hid_report_descriptor)), HIBYTE(sizeof(hid_report_descriptor)),

  /* Endpoint: HID IN (Interrupt) */
  7,
  USB_DESC_TYPE_ENDPOINT,
  0x81,                      /* EP 0x83 IN (interrupt) */
  0x03,                      /* Interrupt */
  0x08, 0x00,                /* wMaxPacketSize = 8 (adjust to report size) */
  0x0A                       /* bInterval (ms) */
};

/* External handle (used by other files) */
extern USBD_HandleTypeDef hUsbDeviceFS;

/* Helper functions returned to the core stack (FS) */
uint8_t *USBD_DeviceDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  *length = sizeof(USBD_DeviceDescriptor);
  return USBD_DeviceDescriptor;
}

uint8_t *USBD_LangIDStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  *length = sizeof(USBD_LangIDDesc);
  return USBD_LangIDDesc;
}

uint8_t *USBD_ManufacturerStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  USBD_GetString((uint8_t *)USBD_MANUFACTURER_STRING, USBD_StrDesc, length);
  return USBD_StrDesc;
}

uint8_t *USBD_ProductStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  USBD_GetString((uint8_t *)USBD_PRODUCT_STRING_FS, USBD_StrDesc, length);
  return USBD_StrDesc;
}

uint8_t *USBD_SerialStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  *length = USB_SIZ_STRING_SERIAL;
  Get_SerialNum();
  return (uint8_t *)USBD_StringSerial;
}

uint8_t *USBD_InterfaceStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
  USBD_GetString((uint8_t *)USBD_INTERFACE_STRING_FS, USBD_StrDesc, length);
  return USBD_StrDesc;
}

///* Return configuration descriptor pointer for composite device */
//uint8_t *USBD_Composite_CfgDesc_FS(USBD_SpeedTypeDef speed, uint16_t *length)
//{
//  *length = sizeof(USBD_Composite_CfgDesc);
//  return USBD_Composite_CfgDesc;
//}

uint8_t *USBD_ConfigStrDescriptor_FS(USBD_SpeedTypeDef speed, uint16_t *length)
{
    USBD_GetString((uint8_t *)USBD_CONFIGURATION_STRING_FS, USBD_StrDesc, length);
    return USBD_StrDesc;
}

/* Return HID report descriptor pointer */
uint8_t *USBD_HID_ReportDesc_FS(uint16_t *length)
{
  *length = HID_JOYSTICK_DESC_LEN;//sizeof(hid_report_descriptor);
  return (uint8_t *)hid_report_descriptor;
}

/**
  * @brief  Create the serial number string descriptor
  *         (reads device unique ID and writes into USBD_StringSerial)
  */
static void Get_SerialNum(void)
{
  uint32_t deviceserial0 = *(uint32_t *) DEVICE_ID1;
  uint32_t deviceserial1 = *(uint32_t *) DEVICE_ID2;
  uint32_t deviceserial2 = *(uint32_t *) DEVICE_ID3;

  deviceserial0 += deviceserial2;

  if (deviceserial0 != 0U)
  {
    IntToUnicode(deviceserial0, &USBD_StringSerial[2], 8);
    IntToUnicode(deviceserial1, &USBD_StringSerial[18], 4);
  }
}

/**
  * @brief  Convert Hex 32Bits value into char
  */
static void IntToUnicode(uint32_t value, uint8_t * pbuf, uint8_t len)
{
  uint8_t idx = 0;

  for (idx = 0; idx < len; idx++)
  {
    uint8_t nibble = (uint8_t)((value >> 28) & 0xF);
    if (nibble < 0xA)
    {
      pbuf[2 * idx] = nibble + '0';
    }
    else
    {
      pbuf[2 * idx] = nibble + 'A' - 10;
    }
    value <<= 4;
    pbuf[2 * idx + 1] = 0;
  }
}

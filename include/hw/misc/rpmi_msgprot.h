 /*
  * rpmi_msgprot.h
  * RPMI message related header file
  *
  *
  * Copyright (c) 2023
  *
  * Authors:
  * Rahul Pathak <rpathak@ventanamicro.com>
  *
  * This program is free software; you can redistribute it and/or modify
  * it under the terms of the GNU General Public License as published by
  * the Free Software Foundation; either version 2 of the License, or
  * (at your option) any later version.

  * This program is distributed in the hope that it will be useful,
  * but WITHOUT ANY WARRANTY; without even the implied warranty of
  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  * GNU General Public License for more details.

  * You should have received a copy of the GNU General Public License along
  * with this program; if not, see <http://www.gnu.org/licenses/>.
  */


#ifndef __RPMI_MSGPROT_H__
#define __RPMI_MSGPROT_H__

/*
 * RPMI Message Header (8 bytes):
 *
 *  7      6      5      4      3      2      1      0
 * +------+------+------+------+------+------+------+------+
 * |    TOKEN     |   DATALEN   | FLAGS|SVC_ID| SRVGRP_ID   |
 * |   (le16)     |   (le16)    | (u8) | (u8) |   (le16)    |
 * +------+------+------+------+------+------+------+------+
 * |                 DATA/PAYLOAD                            |
 * +--------------------------------------------------------+
 */

/** Message Header Offset */
#define RPMI_MSG_HDR_OFFSET                     (0x0)
#define RPMI_MSG_HDR_SIZE                       (8)     /* bytes */

/** Service Group ID: 16-bit LE at offset 0 */
#define RPMI_MSG_SERVICEGROUP_ID_OFFSET         (0x0)

/** Service ID: 8-bit at offset 2 */
#define RPMI_MSG_SERVICE_ID_OFFSET              (0x2)

/** Flags: 8-bit at offset 3 */
#define RPMI_MSG_FLAGS_OFFSET                   (0x3)

#define RPMI_MSG_FLAGS_TYPE_POS                 (0U)
#define RPMI_MSG_FLAGS_TYPE_MASK                (0x7U)
#define RPMI_MSG_FLAGS_DOORBELL_POS             (3U)
#define RPMI_MSG_FLAGS_DOORBELL_MASK            (0x1U << 3)

/** Data length: 16-bit LE at offset 4 */
#define RPMI_MSG_DATALEN_OFFSET                 (0x4)

/** Token: 16-bit LE at offset 6 */
#define RPMI_MSG_TOKEN_OFFSET                   (0x6)
#define RPMI_MSG_TOKEN_MASK                     (0xffffU)

/** Data field */
#define RPMI_MSG_DATA_OFFSET                    (0x8)
#define RPMI_MSG_DATA_SIZE                      (56)    /* bytes (64 - 8) */

/** Minimum message size Header + Data */
#define RPMI_MSG_SIZE_MIN                       (RPMI_MSG_HDR_SIZE + \
                                                 RPMI_MSG_DATA_SIZE)

/** Name length of 16 characters */
#define RPMI_NAME_CHARS_MAX                     (16)

#define le32_t  int32_t
#define le16_t  int16_t
#define u64     uint64_t
#define u32     uint32_t
#define u16     uint16_t
#define u8      uint8_t

#define leu32_t  uint32_t
#define s64     int64_t
#define s32     int32_t
#define s16     int16_t
#define s8      int8_t


/** RPMI Message Header */
struct rpmi_message_header {
        le16_t servicegroup_id;
        u8 service_id;
        u8 flags;
        le16_t datalen;
        le16_t token;
};

/** RPMI Message */
struct rpmi_message {
        struct rpmi_message_header header;
        u8 data[0];
};


/** RPMI Messages Types */
enum rpmi_message_type {
        /* Normal request backed with ack */
        RPMI_MSG_NORMAL_REQUEST = 0x0,
        /* Request without any ack */
        RPMI_MSG_POSTED_REQUEST = 0x1,
        /* Acknowledgment for normal request message */
        RPMI_MSG_ACKNOWLDGEMENT = 0x2,
        /* Notification message */
        RPMI_MSG_NOTIFICATION = 0x3,
};

/** RPMI Error Types */
enum rpmi_error {
    RPMI_SUCCESS            = 0,
    RPMI_ERR_FAILED         = -1,
    RPMI_ERR_NOTSUPP        = -2,
    RPMI_ERR_INVALID_PARAM  = -3,
    RPMI_ERR_DENIED         = -4,
    RPMI_ERR_INVALID_ADDR   = -5,
    RPMI_ERR_ALREADY        = -6,
    RPMI_ERR_EXTENSION      = -7,
    RPMI_ERR_HW_FAULT       = -8,
    RPMI_ERR_BUSY           = -9,
    RPMI_ERR_INVALID_STATE  = -10,
    RPMI_ERR_BAD_RANGE      = -11,
    RPMI_ERR_TIMEOUT        = -12,
    RPMI_ERR_IO             = -13,
    RPMI_ERR_NO_DATA        = -14,
    RPMI_ERR_RESERVED_START = -15,
    RPMI_ERR_RESERVED_END   = -127,
    RPMI_ERR_VENDOR_START   = -128,
};

/* Backward compatibility aliases for old error code names */
#define RPMI_ERR_INVAL      RPMI_ERR_INVALID_PARAM
#define RPMI_ERR_NOTFOUND   RPMI_ERR_INVALID_ADDR
#define RPMI_ERR_OUTOFRANGE RPMI_ERR_BAD_RANGE
#define RPMI_ERR_OUTOFRES   RPMI_ERR_BAD_RANGE
#define RPMI_ERR_HWFAULT    RPMI_ERR_HW_FAULT
#define RPMI_ERR_COMMS      RPMI_ERR_IO
#define RPMI_ERR_IMPL       RPMI_ERR_EXTENSION

/** RPMI Message Arguments */
struct rpmi_message_args {
        u32 flags;
#define RPMI_MSG_FLAGS_NO_TX            (1U << 0)
#define RPMI_MSG_FLAGS_NO_RX            (1U << 1)
#define RPMI_MSG_FLAGS_NO_RX_TOKEN      (1U << 2)
        enum rpmi_message_type type;
        u32 service_id;
        u32 tx_endian_words;
        u32 rx_endian_words;
        u32 rx_token;
};
/*
 *      RPMI SERVICEGROUPS AND SERVICES
 */

/** RPMI ServiceGroups IDs */
enum rpmi_servicegroup_id {
        RPMI_SRVGRP_ID_MIN = 0,
        RPMI_SRVGRP_BASE = 0x0001,
        RPMI_SRVGRP_SYSTEM_MSI = 0x0002,
        RPMI_SRVGRP_SYSTEM_RESET = 0x0003,
        RPMI_SRVGRP_SYSTEM_SUSPEND = 0x0004,
        RPMI_SRVGRP_HSM = 0x0005,
        RPMI_SRVGRP_CPPC = 0x0006,
        RPMI_SRVGRP_VOLTAGE = 0x0007,
        RPMI_SRVGRP_CLOCK = 0x0008,
        RPMI_SRVGRP_DEVICE_POWER = 0x0009,
        RPMI_SRVGRP_PERFORMANCE = 0x000A,
        RPMI_SRVGRP_ID_MAX_COUNT,
};

/** RPMI enable notification request */
struct rpmi_enable_notification_req {
        u32 eventid;
};

#define RPMI_EVT_NAME_MAX_LEN    32
#define RPMI_EVT_MAX_SUBS_PER_SVCGRP    32
#define RPMI_EVT_MAX_EVENTS_PER_SVCGRP    32

/** RPMI enable notification response */
struct rpmi_enable_notification_resp {
        s32 status;
};
/* global struct to store the notification subscribers */
struct grp_subscribers {
    uint32_t state;
    uint32_t subscribers_cnt;
    uint32_t sub_entity_list[RPMI_EVT_MAX_SUBS_PER_SVCGRP];
};

/* global struct to store the events */
struct grp_events {
    uint32_t state;
    uint32_t events_cnt;
    struct {
        uint64_t timestamp;
        uint64_t data;
    } event_data[RPMI_EVT_MAX_EVENTS_PER_SVCGRP];
};

/** RPMI Base ServiceGroup Service IDs */
enum rpmi_base_service_id {
        RPMI_BASE_SRV_ENABLE_NOTIFICATION = 0x01,
        RPMI_BASE_SRV_GET_IMPLEMENTATION_VERSION = 0x02,
        RPMI_BASE_SRV_GET_IMPLEMENTATION_IDN = 0x03,
        RPMI_BASE_SRV_GET_SPEC_VERSION = 0x04,
        RPMI_BASE_SRV_GET_PLATFORM_INFO = 0x05,
        RPMI_BASE_SRV_PROBE_SERVICE_GROUP = 0x06,
        RPMI_BASE_SRV_GET_ATTRIBUTES = 0x07,
};

struct rpmi_base_get_attributes_resp {
        s32 status_code;
#define RPMI_BASE_FLAGS_F0_EV_NOTIFY            (1U << 0)
#define RPMI_BASE_FLAGS_F0_PRIVILEGE            (1U << 1)
        u32 f0;
        u32 f1;
        u32 f2;
        u32 f3;
};

/** RPMI System Reset ServiceGroup Service IDs */
enum rpmi_system_reset_service_id {
        RPMI_SYSRST_SRV_ENABLE_NOTIFICATION = 0x01,
        RPMI_SYSRST_SRV_GET_ATTRIBUTES = 0x02,
        RPMI_SYSRST_SRV_SYSTEM_RESET = 0x03,
        RPMI_SYSRST_SRV_ID_MAX_COUNT,
};

/** RPMI System Reset types */
enum rpmi_sysrst_reset_type {
        RPMI_SYSRST_TYPE_SHUTDOWN = 0,
        RPMI_SYSRST_TYPE_COLD_REBOOT = 1,
        RPMI_SYSRST_TYPE_WARM_REBOOT = 2,
        RPMI_SYSRST_TYPE_MAX,
};

/* Backward compat aliases */
#define RPMI_SYSRST_SHUTDOWN    RPMI_SYSRST_TYPE_SHUTDOWN
#define RPMI_SYSRST_COLD_RESET  RPMI_SYSRST_TYPE_COLD_REBOOT
#define RPMI_SYSRST_WARM_RESET  RPMI_SYSRST_TYPE_WARM_REBOOT
#define RPMI_SYSRST_MAX_IDN_COUNT RPMI_SYSRST_TYPE_MAX
#define RPMI_SYSRST_SRV_GET_SYSTEM_RESET_ATTRIBUTES RPMI_SYSRST_SRV_GET_ATTRIBUTES

/** Response for system reset attributes */
struct rpmi_sysrst_get_reset_attributes_resp {
        s32 status;
#define RPMI_SYSRST_ATTRS_FLAGS_RESETTYPE_POS   (1)
#define RPMI_SYSRST_ATTRS_FLAGS_RESETTYPE_MASK  (1U << 1)
/* Keep old name as alias */
#define RPMI_SYSRST_FLAGS_SUPPORTED_POS         RPMI_SYSRST_ATTRS_FLAGS_RESETTYPE_POS
#define RPMI_SYSRST_FLAGS_SUPPORTED_MASK        RPMI_SYSRST_ATTRS_FLAGS_RESETTYPE_MASK
        u32 flags;
};

/** RPMI System Suspend ServiceGroup Service IDs */
enum rpmi_system_suspend_service_id {
        RPMI_SYSSUSP_SRV_ENABLE_NOTIFICATION = 0x01,
        RPMI_SYSSUSP_SRV_GET_ATTRIBUTES = 0x02,
        RPMI_SYSSUSP_SRV_SYSTEM_SUSPEND = 0x03,
        RPMI_SYSSUSP_SRV_ID_MAX_COUNT,
};

/* Backward compat alias */
#define RPMI_SYSSUSP_SRV_GET_SYSTEM_SUSPEND_ATTRIBUTES RPMI_SYSSUSP_SRV_GET_ATTRIBUTES

/** Response for system suspend attributes */
struct rpmi_syssusp_get_attr_resp {
        s32 status;
#define RPMI_SYSSUSP_ATTRS_FLAGS_SUSPENDTYPE    (1U)
#define RPMI_SYSSUSP_ATTRS_FLAGS_RESUMEADDR     (1U << 1)
/* Keep old names as aliases */
#define RPMI_SYSSUSP_FLAGS_SUPPORTED                    RPMI_SYSSUSP_ATTRS_FLAGS_SUSPENDTYPE
#define RPMI_SYSSUSP_FLAGS_CUSTOM_RESUME_ADDR_SUPPORTED RPMI_SYSSUSP_ATTRS_FLAGS_RESUMEADDR
        u32 flags;
};

struct rpmi_syssusp_req {
        u32 type;
        u32 resume_addr_lo;
        u32 resume_addr_hi;
};

struct rpmi_syssusp_resp {
        s32 status;
};

/** RPMI HSM State Management ServiceGroup Service IDs */
enum rpmi_cpu_hsm_service_id {
        RPMI_HSM_SRV_ENABLE_NOTIFICATION = 0x01,
        RPMI_HSM_SRV_GET_HART_STATUS = 0x02,
        RPMI_HSM_SRV_GET_HART_LIST = 0x03,
        RPMI_HSM_SRV_GET_SUSPEND_TYPES = 0x04,
        RPMI_HSM_SRV_GET_SUSPEND_INFO = 0x05,
        RPMI_HSM_SRV_HART_START = 0x06,
        RPMI_HSM_SRV_HART_STOP = 0x07,
        RPMI_HSM_SRV_HART_SUSPEND = 0x08,
        RPMI_HSM_SRV_ID_MAX_COUNT,
};

/* HSM service group request and response structs */

enum {
    RPMI_HSM_STATE_STARTED         = 0x0,
    RPMI_HSM_STATE_STOPPED         = 0x1,
    RPMI_HSM_STATE_START_PENDING   = 0x2,
    RPMI_HSM_STATE_STOP_PENDING    = 0x3,
    RPMI_HSM_STATE_SUSPENDED       = 0x4,
    RPMI_HSM_STATE_SUSPEND_PENDING = 0x5,
    RPMI_HSM_STATE_RESUME_PENDING  = 0x6,
    RPMI_HSM_MAX_STATES            = 0x7
};

struct rpmi_hsm_hart_start_req {
        u32 hartid;
        u32 start_addr_lo;
        u32 start_addr_hi;
};

struct rpmi_hsm_hart_start_resp {
        s32 status;
};

struct rpmi_hsm_hart_stop_req {
        u32 hartid;
};

struct rpmi_hsm_hart_stop_resp {
        s32 status;
};

struct rpmi_hsm_hart_susp_req {
        u32 hartid;
        u32 suspend_type;
        u32 resume_addr_lo;
        u32 resume_addr_hi;
};

struct rpmi_hsm_hart_susp_resp {
        s32 status;
};

struct rpmi_hsm_get_hart_status_req {
        u32 hartid;
};

struct rpmi_hsm_get_hart_status_resp {
        s32 status;
        u32 hart_status;
};

struct rpmi_hsm_get_hart_list_req {
        u32 start_index;
};

struct rpmi_hsm_get_hart_list_resp {
        s32 status;
        u32 remaining;
        u32 returned;
        /* remaining space need to be adjusted for the above 3 u32's */
        u32 hartid[(RPMI_MSG_DATA_SIZE - (sizeof(u32) * 3)) / sizeof(u32)];
};

struct rpmi_hsm_get_susp_types_req {
        u32 start_index;
};

struct rpmi_hsm_get_susp_types_resp {
        s32 status;
        u32 remaining;
        u32 returned;
        /* remaining space need to be adjusted for the above 3 u32's */
        u32 types[(RPMI_MSG_DATA_SIZE - (sizeof(u32) * 3)) / sizeof(u32)];
};

struct rpmi_hsm_get_susp_info_req {
        u32 suspend_type;
};

struct rpmi_hsm_get_susp_info_resp {
        s32 status;
        u32 flags;
#define RPMI_HSM_SUSPEND_INFO_FLAGS_TIMER_STOP  (1U)
/* Keep old name as alias */
#define RPMI_HSM_FLAGS_LOCAL_TIME_STOP  RPMI_HSM_SUSPEND_INFO_FLAGS_TIMER_STOP
        u32 entry_latency_us;
        u32 exit_latency_us;
        u32 wakeup_latency_us;
        u32 min_residency_us;
};

/** RPMI CPPC ServiceGroup Service IDs */
enum rpmi_cppc_service_id {
        RPMI_CPPC_SRV_ENABLE_NOTIFICATION = 0x01,
        RPMI_CPPC_SRV_PROBE_REG = 0x02,
        RPMI_CPPC_SRV_READ_REG = 0x03,
        RPMI_CPPC_SRV_WRITE_REG = 0x04,
        RPMI_CPPC_SRV_GET_FAST_CHANNEL_REGION = 0x05,
        RPMI_CPPC_SRV_GET_FAST_CHANNEL_OFFSET = 0x06,
        RPMI_CPPC_SRV_GET_HART_LIST = 0x07,
        RPMI_CPPC_SRV_MAX_COUNT,
};

/* Backward compat aliases */
#define RPMI_CPPC_SRV_GET_FAST_CHANNEL_ADDR RPMI_CPPC_SRV_GET_FAST_CHANNEL_REGION
#define RPMI_CPPC_SRV_POKE_FAST_CHANNEL     RPMI_CPPC_SRV_GET_FAST_CHANNEL_OFFSET

struct rpmi_cppc_probe_req {
        u32 hart_id;
        u32 reg_id;
};

struct rpmi_cppc_probe_resp {
        s32 status;
        u32 reg_len;
};

struct rpmi_cppc_read_reg_req {
        u32 hart_id;
        u32 reg_id;
};

struct rpmi_cppc_read_reg_resp {
        s32 status;
        u32 data_lo;
        u32 data_hi;
};

struct rpmi_cppc_write_reg_req {
        u32 hart_id;
        u32 reg_id;
        u32 data_lo;
        u32 data_hi;
};

struct rpmi_cppc_write_reg_resp {
        s32 status;
};

struct rpmi_cppc_get_fast_channel_addr_req {
        u32 hart_id;
};

struct rpmi_cppc_get_fast_channel_addr_resp {
        s32 status;
#define RPMI_CPPC_FAST_CHANNEL_FLAGS_DB_WIDTH_POS       1
#define RPMI_CPPC_FAST_CHANNEL_FLAGS_DB_WIDTH_MASK      \
                        (3U << RPMI_CPPC_FAST_CHANNEL_FLAGS_DB_WIDTH_POS)
#define RPMI_CPPC_FAST_CHANNEL_FLAGS_DB_SUPPORTED       (1U << 0)
#define RPMI_CPPC_FAST_CHANNEL_CPPC_MODE_POS            3
#define RPMI_CPPC_FAST_CHANNEL_CPPC_MODE_MASK           (3U << 3)
        u32 flags;
        u32 addr_lo;
        u32 addr_hi;
        u32 db_addr_lo;
        u32 db_addr_hi;
        u32 db_id_lo;
        u32 db_id_hi;
};

enum rpmi_cppc_fast_channel_db_width {
        RPMI_CPPC_FAST_CHANNEL_DB_WIDTH_8 = 0x0,
        RPMI_CPPC_FAST_CHANNEL_DB_WIDTH_16 = 0x1,
        RPMI_CPPC_FAST_CHANNEL_DB_WIDTH_32 = 0x2,
        RPMI_CPPC_FAST_CHANNEL_DB_WIDTH_64 = 0x3,
};

struct rpmi_cppc_hart_list_req {
        u32 start_index;
};

struct rpmi_cppc_hart_list_resp {
        s32 status;
        u32 remaining;
        u32 returned;
        /* remaining space need to be adjusted for the above 3 u32's */
        u32 hartid[(RPMI_MSG_DATA_SIZE - (sizeof(u32) * 3)) / sizeof(u32)];
};

enum rpmi_clock_service_id {
    RPMI_CLK_SRV_ENABLE_NOTIFICATION = 0x01,
    RPMI_CLK_SRV_GET_NUM_CLOCKS = 0x02,
    RPMI_CLK_SRV_GET_ATTRIBUTES = 0x03,
    RPMI_CLK_SRV_GET_SUPPORTED_RATES = 0x04,
    RPMI_CLK_SRV_SET_CONFIG = 0x05,
    RPMI_CLK_SRV_GET_CONFIG = 0x06,
    RPMI_CLK_SRV_SET_RATE = 0x07,
    RPMI_CLK_SRV_GET_RATE = 0x08,
    RPMI_CLK_SRV_ID_MAX_COUNT,
};

/* Backward compat alias */
#define RPMI_CLK_SRV_GET_SYSTEM_CLOCKS  RPMI_CLK_SRV_GET_NUM_CLOCKS

#define SET_TOKEN(msg, seq)         \
({                      \
    struct rpmi_message *m_mbuf = msg;  \
    m_mbuf->header.token = htole16((uint16_t)(seq));     \
})

#define GET_TOKEN(msg)              \
({                      \
    struct rpmi_message *m_mbuf = msg;  \
    (uint32_t)le16toh(m_mbuf->header.token);           \
})

#define SET_DATALEN(msg, dlen)              \
({                      \
    struct rpmi_message *m_mbuf = msg;  \
    m_mbuf->header.datalen = htole16((uint16_t)(dlen));           \
})

#define GET_DATALEN(msg)              \
({                      \
    struct rpmi_message *m_mbuf = msg;  \
    (uint32_t)le16toh(m_mbuf->header.datalen);           \
})

#define GET_MESSAGE_TYPE(msg)                           \
({                                      \
    struct rpmi_message *m_mbuf = msg;  \
    (uint32_t)((m_mbuf->header.flags & RPMI_MSG_FLAGS_TYPE_MASK) >>  \
               RPMI_MSG_FLAGS_TYPE_POS);                \
})

#define GET_SERVICE_ID(msg)                         \
({                                      \
    struct rpmi_message *m_mbuf = msg;  \
    (uint32_t)(m_mbuf->header.service_id);                \
})

#define GET_SERVICEGROUP_ID(msg)                        \
({                                      \
    struct rpmi_message *m_mbuf = msg;  \
    (uint32_t)le16toh(m_mbuf->header.servicegroup_id);    \
})

/**
 * pack_message() - Pack RPMI Message.
 * @type: message type
 * @srvgrpid: service group id
 * @srvid: service id
 * @token: message token
 * @dlen: data/payload size
 * @dbuf: buffer with data
 * @msgbuf: rpmi message buffer
 *
 * Return: none
 */
void rpmi_pack_message(uint32_t type, uint32_t srvgrpid,
               uint32_t srvid, uint32_t token, uint32_t dlen, void *dbuf,
               struct rpmi_message *msgbuf);

#endif /* !__RPMI_MSGPROT_H__ */

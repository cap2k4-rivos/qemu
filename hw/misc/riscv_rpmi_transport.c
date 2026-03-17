 /*
  * riscv_rpmi_transport.c
  * RPMI sharedmemory and transport queue handling routines.
  *
  * Copyright (c) 2023
  *
  * Authors:
  * Rahul Pathak <rpathak@ventanamicro.com>
  * Subrahmanya Lingapa <slingappa@ventanamicro.com>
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

#include "qemu/osdep.h"
#include "hw/core/sysbus.h"
#include "qapi/error.h"
#include "qemu/log.h"
#include "qemu/module.h"
#include "system/runstate.h"
#include "system/address-spaces.h"
#include "hw/core/qdev.h"
#include "hw/riscv/numa.h"
#include "riscv_rpmi_transport.h"

/*
 * Queue layout matching OpenSBI's rpmi_shmem transport:
 *
 * Slot 0: HEAD pointer (le32_t at byte offset 0 of the slot)
 * Slot 1: TAIL pointer (le32_t at byte offset 0 of the slot)
 * Slot 2..N: Message slots
 *
 * Each slot is RPMI_QUEUE_SLOT_SIZE bytes.
 * Total queue size = RPMI_QUEUE_SIZE bytes.
 */

#define RPMI_QUEUE_HEAD_SLOT    0
#define RPMI_QUEUE_TAIL_SLOT    1
#define RPMI_QUEUE_HEADER_SLOTS 2

/* Raw queue buffer - interpreted slot-by-slot */
struct smq_queue_raw {
    uint8_t data[RPMI_QUEUE_SIZE];
};

struct smq_queue_ctx {
    unsigned int queue_id;
    size_t slot_size;
    size_t num_slots;   /* number of DATA slots (excluding head/tail slots) */
    /* Type of queue - REQ or ACK */
    enum rpmi_queue_type queue_type;
    /* Is message available in queue */
    bool message_pending;
    struct smq_queue_raw *queue;
};

/* Helpers to access head/tail pointers within the raw queue */
static inline volatile int32_t *smq_head_ptr(struct smq_queue_ctx *qctx)
{
    return (volatile int32_t *)(qctx->queue->data +
                                RPMI_QUEUE_HEAD_SLOT * qctx->slot_size);
}

static inline volatile int32_t *smq_tail_ptr(struct smq_queue_ctx *qctx)
{
    return (volatile int32_t *)(qctx->queue->data +
                                RPMI_QUEUE_TAIL_SLOT * qctx->slot_size);
}

static inline void *smq_slot_ptr(struct smq_queue_ctx *qctx, int idx)
{
    return qctx->queue->data +
           (RPMI_QUEUE_HEADER_SLOTS + idx) * qctx->slot_size;
}

/* Main structure for the complete shared memory queues data structure */
struct rpmi_xport_ctx {
    char name[32];
    hwaddr shm_base;
    hwaddr regs_base;
    hwaddr fcm_base;
    uint64_t harts_mask;
    uint64_t service_grp_mask;
    uint32_t queue_count;
    void *clock_data;
    struct smq_queue_ctx queue_ctx_table[RPMI_QUEUE_IDX_MAX_COUNT];
    struct smq_queue_raw queue_buf[RPMI_NUM_QUEUES];
};

#define RPMI_MAX_TRANSPORTS 16
static struct rpmi_xport_ctx rpmi_xports[RPMI_MAX_TRANSPORTS];
static int num_rpmi_xports;

hwaddr rpmi_get_fcm_base(int xport_id)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    return xport_ctx->fcm_base;
}

int rpmi_get_svc_grps(int xport_id)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    return xport_ctx->service_grp_mask;
}

uint64_t rpmi_get_harts_mask(int xport_id)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    return xport_ctx->harts_mask;
}

void *rpmi_get_clock_data(int xport_id)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    return xport_ctx->clock_data;
}

void rpmi_init_transport(int xport_id, hwaddr shm_addr, hwaddr reg_addr,
                         hwaddr fcm_addr, int socket_num, uint64_t harts_mask,
                         void *clock_data)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    int q;
    /* Number of data slots = total slots - 2 header slots */
    size_t num_data_slots = (RPMI_QUEUE_SIZE / RPMI_QUEUE_SLOT_SIZE)
                            - RPMI_QUEUE_HEADER_SLOTS;

    sprintf(xport_ctx->name, "rpmi.xport.%02d", xport_id);
    xport_ctx->shm_base = shm_addr;
    xport_ctx->regs_base = reg_addr;
    xport_ctx->fcm_base = fcm_addr;
    xport_ctx->clock_data = clock_data;
    xport_ctx->queue_count = RPMI_NUM_QUEUES;

    for (q = 0; q < RPMI_NUM_QUEUES; q++) {
        xport_ctx->queue_ctx_table[q].queue_id = q;
        xport_ctx->queue_ctx_table[q].slot_size = RPMI_QUEUE_SLOT_SIZE;
        xport_ctx->queue_ctx_table[q].num_slots = num_data_slots;
        xport_ctx->queue_ctx_table[q].queue = &xport_ctx->queue_buf[q];
    }

    xport_ctx->harts_mask = harts_mask;
    xport_ctx->service_grp_mask = (1 << RPMI_SRVGRP_BASE);
    if (socket_num == -1) {
        /* initialize SOC transport */
        xport_ctx->service_grp_mask |= ((1 << RPMI_SRVGRP_SYSTEM_RESET) |
                                        (1 << RPMI_SRVGRP_SYSTEM_SUSPEND));
        if (clock_data)
            xport_ctx->service_grp_mask |= (1 << RPMI_SRVGRP_CLOCK);
    }
    if (harts_mask) {
        /* initialize socket transport */
        xport_ctx->service_grp_mask |= ((1 << RPMI_SRVGRP_HSM) |
                                        (1 << RPMI_SRVGRP_CPPC));
    }

    num_rpmi_xports++;
}

static struct smq_queue_ctx *__get_queue_ctx(unsigned int xport_id,
                                             unsigned int queue_id)
{
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];

    if (queue_id > xport_ctx->queue_count) {
        return NULL;
    }

    return &xport_ctx->queue_ctx_table[queue_id];
}

static bool __smq_queue_full(struct smq_queue_ctx *qctx)
{
    int32_t head = le32toh(*smq_head_ptr(qctx));
    int32_t tail = le32toh(*smq_tail_ptr(qctx));
    return ((tail + 1) % qctx->num_slots) == head;
}

static bool __smq_queue_empty(struct smq_queue_ctx *qctx)
{
    int32_t head = le32toh(*smq_head_ptr(qctx));
    int32_t tail = le32toh(*smq_tail_ptr(qctx));
    return head == tail;
}

static int __smq_dequeue(struct smq_queue_ctx *qctx, void *data)
{
    int32_t head;

    if (__smq_queue_empty(qctx)) {
        return RPMI_ERR_NO_DATA;
    }

    head = le32toh(*smq_head_ptr(qctx));
    memcpy(data, smq_slot_ptr(qctx, head), qctx->slot_size);
    *smq_head_ptr(qctx) = htole32((head + 1) % qctx->num_slots);

    smp_wmb();
    return RPMI_SUCCESS;
}

static int __smq_enqueue(struct smq_queue_ctx *qctx, void *data)
{
    int32_t tail;

    if (__smq_queue_full(qctx)) {
        return RPMI_ERR_BAD_RANGE;
    }

    tail = le32toh(*smq_tail_ptr(qctx));
    memcpy(smq_slot_ptr(qctx, tail), data, qctx->slot_size);
    *smq_tail_ptr(qctx) = htole32((tail + 1) % qctx->num_slots);

    smp_wmb();
    return RPMI_SUCCESS;
}

__UNUSED__ static int smq_is_empty(unsigned int xport_id, unsigned int queue_id)
{
    struct smq_queue_ctx *qctx;

    qctx = __get_queue_ctx(xport_id, queue_id);
    if (!qctx) {
        return RPMI_ERR_INVALID_ADDR;
    }

    return RPMI_SUCCESS;
}

int smq_dequeue(unsigned int xport_id, unsigned int queue_id, void *data)
{
    int ret;
    struct smq_queue_ctx *qctx;
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];

    if ((queue_id > xport_ctx->queue_count) || !data) {
        printf("smq_dequeue(): queue_id or data invalid\n");
        return RPMI_ERR_INVALID_PARAM;
    }

    qctx = __get_queue_ctx(xport_id, queue_id);
    if (!qctx) {
        printf("smq_dequeue(): error in getting the queue context\n");
        return RPMI_ERR_INVALID_ADDR;
    }

    ret = __smq_dequeue(qctx, data);
    if (ret) {
        return ret;
    }

    return RPMI_SUCCESS;
}

int smq_enqueue(unsigned int xport_id, unsigned int queue_id, void *data)
{
    int ret;
    struct smq_queue_ctx *qctx;
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];

    if ((queue_id > xport_ctx->queue_count) || !data) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "smq_enqueue(): queue_id or data invalid, xport)id: %x, qid: %x(max: %d), data: %p\n",
                xport_id, queue_id, xport_ctx->queue_count, data);
        return RPMI_ERR_INVALID_PARAM;
    }

    qctx = __get_queue_ctx(xport_id, queue_id);
    if (!qctx) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "smq_enqueue(): error in getting the queue context\n");
        return RPMI_ERR_INVALID_ADDR;
    }

    ret = __smq_enqueue(qctx, data);
    if (ret) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "smq_enqueue(): error in enqueue the data\n");
        return ret ;
    }

    return RPMI_SUCCESS;

}

void rpmi_pack_message(uint32_t type, uint32_t srvgrpid,
        uint32_t srvid, uint32_t token, uint32_t dlen, void *dbuf,
        struct rpmi_message *msgbuf)
{
    /* Pack new-format header fields */
    msgbuf->header.servicegroup_id = htole16((uint16_t)srvgrpid);
    msgbuf->header.service_id = (uint8_t)srvid;
    msgbuf->header.flags = (uint8_t)((type & RPMI_MSG_FLAGS_TYPE_MASK)
                                     << RPMI_MSG_FLAGS_TYPE_POS);
    SET_DATALEN(msgbuf, dlen);
    SET_TOKEN(msgbuf, token);

    if (dlen && dbuf) {
        memcpy((int32_t *)msgbuf->data, (int32_t *)dbuf, dlen);
    }

    return;
}

void dump_rpmi_msg(unsigned int xport_id, struct rpmi_message *msg)
{
    qemu_log_mask(LOG_GUEST_ERROR, "%s:  rpmi msg data:\n", __func__);
    qemu_log_mask(LOG_GUEST_ERROR,
            "%s: xport_id: %d, token: %d, datalen: %x,"
            "type: %x, svc_id: %x, svc_grp_id: %x\n", __func__,
            xport_id,
            GET_TOKEN(msg),
            GET_DATALEN(msg),
            GET_MESSAGE_TYPE(msg),
            GET_SERVICE_ID(msg),
            GET_SERVICEGROUP_ID(msg)
            );
}

int handle_rpmi_msg(struct rpmi_message *msg, int xport_id)
{
    int rc = 0;
    int svc_grp_id;

    svc_grp_id = GET_SERVICEGROUP_ID(msg);
    dump_rpmi_msg(xport_id, msg);
    qemu_log_mask(LOG_GUEST_ERROR, "%s:%d: svc_grp_id: %d, xport_id: %x\n",
            __func__, __LINE__, svc_grp_id, xport_id);

    switch (svc_grp_id) {
    case RPMI_SRVGRP_BASE:
        handle_rpmi_grp_base(msg, xport_id);
        break;

    case RPMI_SRVGRP_CPPC:
        handle_rpmi_grp_cppc(msg, xport_id);
        break;

    case RPMI_SRVGRP_HSM:
        handle_rpmi_grp_hsm(msg, xport_id);
        break;

    case RPMI_SRVGRP_SYSTEM_RESET:
        handle_rpmi_grp_sys_reset(msg, xport_id);
        break;

    case RPMI_SRVGRP_SYSTEM_SUSPEND:
        handle_rpmi_grp_suspend(msg, xport_id);
        break;

    case RPMI_SRVGRP_CLOCK:
        handle_rpmi_grp_clock(msg, xport_id);
        break;
    default:
        qemu_log_mask(LOG_GUEST_ERROR, "%s: Unhandled service group id: %x\n",
                __func__, svc_grp_id);
    }

    return rc;
}

void handle_rpmi_shm(int xport_id)
{
    AddressSpace *as = &address_space_memory;
    MemTxResult result = MEMTX_OK;
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    hwaddr addr = (hwaddr)xport_ctx->shm_base;
    uint32_t qid;
    uint32_t *data = (uint32_t *)&xport_ctx->queue_buf;
    uint32_t data_sz = RPMI_QUEUE_SIZE * RPMI_NUM_QUEUES;
    uint8_t queue_data[RPMI_QUEUE_SLOT_SIZE];
    uint32_t rc;

    /*read complete RPMI shared memory into a local copy */
    result = address_space_rw(as, addr, MEMTXATTRS_UNSPECIFIED,
            (void *)data, data_sz, false);
    if (result != MEMTX_OK) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "%s: Bad address %" HWADDR_PRIx
                " for mem read, rc: %x\n", __func__, addr, result);
        return;
    }

    /* fetch messages, from only a2p request the queue */
    for (qid = 0; qid < RPMI_QUEUE_IDX_P2A_ACK; qid++)   {
        struct rpmi_message *msg = (struct rpmi_message *)&queue_data;

        qemu_log_mask(LOG_GUEST_ERROR, "%s:  qid: %d\n", __func__, qid);

        /* fetch all the messages, from this queue */
        do {
            rc = smq_dequeue(xport_id, qid, queue_data);
            if (rc == RPMI_SUCCESS) {
                if (handle_rpmi_msg(msg, xport_id)) {
                    break;
                }
                memset(&queue_data, 0, sizeof(queue_data));
            }
        } while (rc == RPMI_SUCCESS);
    }

    /*
     * write complete RPMI shared memory from local copy,
     * to reflect the changes
     */
    result = address_space_rw(as, addr, MEMTXATTRS_UNSPECIFIED,
            (void *)data, data_sz, true);
    if (result != MEMTX_OK) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "%s: Bad address %" HWADDR_PRIx
                " for mem write, rc: %x\n", __func__, addr, result);
        return;
    }
}

void handle_rpmi_fcm(int xport_id)
{
    AddressSpace *as = &address_space_memory;
    MemTxResult result = MEMTX_OK;
    struct rpmi_xport_ctx *xport_ctx = &rpmi_xports[xport_id];
    hwaddr addr = xport_ctx->fcm_base;
    uint8_t data[RPMI_PER_HART_FCM_SIZE * MAX_HARTS] ;
    uint32_t data_sz = RPMI_PER_HART_FCM_SIZE * MAX_HARTS ;
    int modified_harts;

    /*read memory into a local copy */
    result = address_space_rw(as, addr, MEMTXATTRS_UNSPECIFIED,
            (void *)&data, data_sz, false);
    if (result != MEMTX_OK) {
        qemu_log_mask(LOG_GUEST_ERROR,
                "%s: Bad address %" HWADDR_PRIx
                " for mem read, rc: %x\n", __func__, addr, result);
        return;
    }

    modified_harts = handle_rpmi_cppc_fcm(data);

    if (modified_harts) {
        /*write memory from a local copy, only if its modified */
        result = address_space_rw(as, addr, MEMTXATTRS_UNSPECIFIED,
                                  (void *)&data, data_sz, true);
        if (result != MEMTX_OK) {
            qemu_log_mask(LOG_GUEST_ERROR,
                          "%s: Bad address %" HWADDR_PRIx
                          " for mem write, rc: %x\n", __func__, addr, result);
            return;
        }
    }

}

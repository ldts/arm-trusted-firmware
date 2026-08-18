/*
 * Copyright (c) 2026, Qualcomm Technologies, Inc. and/or its subsidiaries.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef IPCC_INTERNAL_H
#define IPCC_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include <drivers/qti/ipcc/ipcc.h>

/* Only the clients a chipset instantiates are listed; absence rejects. */
struct ipcc_client_cfg {
	enum ipcc_client client;
	/* Reach this client over its direct trigger, not the router. */
	bool use_direct;
};

/* One request for either backend; base and idx are router-only. */
struct ipcc_signal_req {
	uintptr_t base;			/* resolved SEND page */
	enum ipcc_client cid;
	uint32_t idx;			/* physical client index */
	uint16_t sig_lo;
	uint16_t sig_hi;
	size_t num_sigs;		/* protocol signals per client */
};

/*
 * A NULL backend pointer means the protocol lacks that mechanism. The config
 * is const (.rodata), so these pointers are read-only.
 */
typedef int32_t (*ipcc_backend_fn)(const struct ipcc_signal_req *req);

enum ipcc_backend_type {
	IPCC_BACKEND_DIRECT = 0,
	IPCC_BACKEND_ROUTER = 1,
};

struct ipcc_proto_cfg {
	uint16_t protocol_id;
	/* Signals per client; varies by target and by protocol. */
	uint16_t num_sigs;
	uint32_t num_clients;
	uintptr_t phys_base;	/* protocol block base, 0 if no router */
	const struct ipcc_client_cfg *clients;
	struct ipcc_backend_fn backend[2];	/* direct, router */
};

struct ipcc_cfg {
	const struct ipcc_proto_cfg *protocols;
	uint32_t num_protocols;
	enum ipcc_client client;	/* client ID of this EL3 */
	/* Base of IPC_CONFIG.TOP_MODE and IPC_TRACE, not a protocol base. */
	uintptr_t ctrl_base;
	/* True where no TME owns those two, so EL3 programs them itself. */
	bool no_tme_cfg;
	/* Value for IPC_CONFIG.TOP_MODE.MODE: true = router, false = direct. */
	bool router_mode;
	/* Client pages packed from 0: physical index is the clients[] row. */
	bool hw_mem_opt;
};

/*
 * Mutable driver state, kept apart from the const config so that table can
 * live in read-only memory. Holds addresses only, never code pointers.
 */
struct ipcc_drv_ctxt {
	/* Chipset description this build was handed, NULL until init. */
	const struct ipcc_cfg *cfg;
	/* Router page base resolved per protocol at init; 0 = unresolved. */
	uintptr_t base[IPCC_PROTO_TOTAL];
	uint32_t hw_version;
};

/* Provided by <chipset>/ipcc_config.c. */
extern const struct ipcc_cfg *const ipcc_chipset_cfg;

const struct ipcc_drv_ctxt *ipcc_get_drv_ctxt(void);

int32_t ipcc_router_backend(const struct ipcc_signal_req *req);

/* A signal with no direct encoding has out_mask == 0 and is rejected. */
struct ipcc_direct_signal {
	uint32_t out_mask;
};

struct ipcc_direct_client {
	uint32_t num_signals;
	const struct ipcc_direct_signal *signals;
	uintptr_t reg_base;		/* outgoing trigger register */
};

struct ipcc_direct_cfg {
	uint32_t num_clients;
	const struct ipcc_direct_client *clients;
};

/* Provided by <chipset>/ipcc_config.c, NULL when no direct path exists. */
extern const struct ipcc_direct_cfg *const ipcc_chipset_direct_cfg;

int32_t ipcc_direct_backend(const struct ipcc_signal_req *req);

#endif /* IPCC_INTERNAL_H */

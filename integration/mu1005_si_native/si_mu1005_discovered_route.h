/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MU1005_SI_DISCOVERED_ROUTE_H
#define MU1005_SI_DISCOVERED_ROUTE_H
#include "stock_route.h"
#include "si_mu1005_listener.h"
/* Reuse the original route and the target's controller lookup. All actual
 * owner, metadata, receiver and cleanup providers remain external. The
 * reader must be independently scoped to the exact executing SI image.
 * This adapter neither authenticates a phone nor creates an owner lease. */
typedef struct {
 MuStockRoute stock;
 MuStockRouteOps original;
 struct mu_si_reader reader;
 uint32_t controller;
} MuDiscoveredStockRoute;
int mu_discovered_stock_init(MuDiscoveredStockRoute*,const MuStockRouteOps*,
 const struct mu_si_reader*,const char*,const char*);
MuAutoProvider mu_discovered_stock_provider(MuDiscoveredStockRoute*);
#endif

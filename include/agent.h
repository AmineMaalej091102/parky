#ifndef AGENT_H
#define AGENT_H

#include "models.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PARKING_AVAILABLE 0
#define PARKING_OCCUPIED 1
#define PARKING_RESERVED 2

#define RESERVATION_PENDING 0
#define RESERVATION_APPROVED 1
#define RESERVATION_REJECTED 2

int agent_get_assigned_parking(ParkyData *data, int agentId, Parking *parking);
int agent_free_spot(ParkyData *data, int parkingId);
int agent_occupy_spot(ParkyData *data, int parkingId);

int agent_add_service(ParkyData *data, const Service *service);
int agent_update_service(ParkyData *data, const Service *service);
int agent_delete_service(ParkyData *data, int serviceId);
int agent_list_services(const ParkyData *data, Service *output, int maxCount);

int agent_approve_reservation(ParkyData *data, int reservationId);
int agent_reject_reservation(ParkyData *data, int reservationId);
int agent_list_reservations(const ParkyData *data, int parkingId, Reservation *output, int maxCount);

// Backward compatibility
int agent_set_spot_status(ParkyData *data, int parkingId, int status);
int agent_resolve_reservation(ParkyData *data, int reservationId, int approved);

int agent_submit_issue(ParkyData *data, int agentId,
                       const char *subject, const char *description);

// Legacy alias kept for the v3 UI which calls agent_submit_complaint.
int agent_submit_complaint(ParkyData *data, int agentId,
                           const char *subject, const char *description);

#ifdef __cplusplus
}
#endif

#endif
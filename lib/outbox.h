#pragma once

#include <stddef.h>
#include <stdint.h>

#include "view.h"

/**
 * @brief Packets waiting to be sent, packed back to back into one buffer
 *
 * The first packet always starts at the beginning of the buffer.
 */
typedef struct pcp_outbox {
  view_t buffer;
  /// Bytes the packets take up
  size_t used;
  size_t count;
  /// How many packets `sizes` has room for
  size_t capacity;
  /// The size of each packet, in order
  uint16_t *sizes;
  /// Whether the first packet was handed out to be sent
  bool sent;
} pcp_outbox_t;

/**
 * @brief Start with an empty outbox
 *
 * @param[in] sizes Room for `capacity` sizes, has to outlive the outbox
 */
void pcp_outbox_init(pcp_outbox_t *outbox,
                     view_t buffer,
                     size_t capacity,
                     uint16_t sizes[capacity]);

/**
 * @brief Make room for a packet at the end
 *
 * @returns Where to write the packet, `size` bytes. Empty if it doesn't fit.
 */
view_t pcp_outbox_push(pcp_outbox_t *outbox, size_t size);

/**
 * @brief Remove the packet pcp_outbox_next() handed out, if any
 */
void pcp_outbox_drop_sent(pcp_outbox_t *outbox);

/**
 * @brief Hand out the first packet to be sent
 *
 * It stays in the outbox until pcp_outbox_drop_sent().
 *
 * @returns The packet, empty if there's none
 */
const_view_t pcp_outbox_next(pcp_outbox_t *outbox);

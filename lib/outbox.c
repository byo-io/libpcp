#include "outbox.h"

#include <assert.h>
#include <string.h>

void pcp_outbox_init(pcp_outbox_t *outbox,
                     view_t buffer,
                     size_t capacity,
                     uint16_t sizes[capacity]) {
  assert(outbox);
  assert(buffer.data);
  assert(sizes || capacity == 0);

  *outbox = (pcp_outbox_t){
      .buffer = buffer,
      .used = 0,
      .count = 0,
      .capacity = capacity,
      .sizes = sizes,
      .sent = false,
  };
}

view_t pcp_outbox_push(pcp_outbox_t *outbox, size_t size) {
  assert(outbox);
  assert(size > 0 && size <= UINT16_MAX);

  if (outbox->count == outbox->capacity ||
      size > outbox->buffer.size - outbox->used) {
    return (view_t){.size = 0, .data = nullptr};
  }

  auto const result =
      (view_t){.size = size, .data = outbox->buffer.data + outbox->used};
  outbox->sizes[outbox->count++] = (uint16_t)size;
  outbox->used += size;
  return result;
}

void pcp_outbox_drop_sent(pcp_outbox_t *outbox) {
  assert(outbox);

  if (!outbox->sent) {
    return;
  }

  assert(outbox->count > 0);
  size_t const size = outbox->sizes[0];
  outbox->used -= size;
  outbox->count -= 1;
  memmove(outbox->buffer.data, outbox->buffer.data + size, outbox->used);
  memmove(outbox->sizes, outbox->sizes + 1,
          outbox->count * sizeof(outbox->sizes[0]));
  outbox->sent = false;
}

const_view_t pcp_outbox_next(pcp_outbox_t *outbox) {
  assert(outbox);

  if (outbox->count == 0) {
    return (const_view_t){.size = 0, .data = nullptr};
  }

  outbox->sent = true;
  return (const_view_t){.size = outbox->sizes[0], .data = outbox->buffer.data};
}

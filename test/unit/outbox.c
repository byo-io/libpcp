#include <string.h>
#include <unity.h>

#include "outbox.h"
#include "runner.h"

static uint8_t buffer[10];
static uint16_t sizes[3];
static pcp_outbox_t outbox;

static void init() {
  memset(buffer, 0, sizeof(buffer));
  pcp_outbox_init(&outbox, (view_t){.size = sizeof(buffer), .data = buffer},
                  sizeof(sizes) / sizeof(sizes[0]), sizes);
}

static void push(size_t size, uint8_t fill) {
  auto const dst = pcp_outbox_push(&outbox, size);
  TEST_ASSERT_NOT_NULL(dst.data);
  TEST_ASSERT_EQUAL_size_t(size, dst.size);
  memset(dst.data, fill, size);
}

static void test_outbox_empty() {
  init();
  TEST_ASSERT_NULL(pcp_outbox_next(&outbox).data);
}

static void test_outbox_first_in_first_out() {
  init();
  push(3, 0xA);
  push(4, 0xB);

  auto packet = pcp_outbox_next(&outbox);
  TEST_ASSERT_EQUAL_PTR(buffer, packet.data);
  TEST_ASSERT_EQUAL_size_t(3, packet.size);
  TEST_ASSERT_EACH_EQUAL_UINT8(0xA, packet.data, 3);

  pcp_outbox_drop_sent(&outbox);
  packet = pcp_outbox_next(&outbox);
  TEST_ASSERT_EQUAL_PTR(buffer, packet.data);
  TEST_ASSERT_EQUAL_size_t(4, packet.size);
  TEST_ASSERT_EACH_EQUAL_UINT8(0xB, packet.data, 4);

  pcp_outbox_drop_sent(&outbox);
  TEST_ASSERT_NULL(pcp_outbox_next(&outbox).data);
}

static void test_outbox_keeps_packet_until_dropped() {
  init();
  push(3, 0xA);

  pcp_outbox_drop_sent(&outbox);
  TEST_ASSERT_EQUAL_size_t(3, pcp_outbox_next(&outbox).size);
  TEST_ASSERT_EQUAL_size_t(3, pcp_outbox_next(&outbox).size);
}

static void test_outbox_full_buffer() {
  init();
  push(8, 0xA);
  TEST_ASSERT_NULL(pcp_outbox_push(&outbox, 3).data);
  push(2, 0xB);

  // sending the first one makes room
  pcp_outbox_next(&outbox);
  pcp_outbox_drop_sent(&outbox);
  push(8, 0xC);
}

static void test_outbox_full_sizes() {
  init();
  push(1, 0xA);
  push(1, 0xB);
  push(1, 0xC);
  TEST_ASSERT_NULL(pcp_outbox_push(&outbox, 1).data);
}

void outbox_tests() {
  RUN_TEST(test_outbox_empty);
  RUN_TEST(test_outbox_first_in_first_out);
  RUN_TEST(test_outbox_keeps_packet_until_dropped);
  RUN_TEST(test_outbox_full_buffer);
  RUN_TEST(test_outbox_full_sizes);
}

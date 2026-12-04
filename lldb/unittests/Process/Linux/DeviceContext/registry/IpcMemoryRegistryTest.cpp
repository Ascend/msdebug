/*
 * -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2026 Huawei Technologies Co.,Ltd.
 *
 * MindStudio is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 * PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 * KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 * NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE. See the
 * Mulan PSL v2 for more details.
 * -------------------------------------------------------------------------
 */

#ifdef MS_DEBUGGER
#include "IpcMemoryRegistry.h"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <future>
#include <thread>
#include <vector>

using namespace lldb_private;

namespace {

IpcMemoryRecord MakeRecord(uint64_t phys, uint64_t virt, size_t size) {
  IpcMemoryRecord record;
  record.phys_start = phys;
  record.virt_start = virt;
  record.size = size;
  record.key = {'k'};
  return record;
}

} // namespace

TEST(IpcMemoryRegistryTest, AddRejectsInvalidAndOverlap) {
  IpcMemoryRegistry registry;
  EXPECT_FALSE(registry.Add(MakeRecord(0x1000, 0x8000, 0)));
  EXPECT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));
  EXPECT_FALSE(registry.Add(MakeRecord(0x1000, 0x9000, 0x100)));
  EXPECT_FALSE(registry.Add(MakeRecord(0x1080, 0x9000, 0x100)));
  EXPECT_FALSE(registry.Add(MakeRecord(0x0f80, 0x7000, 0x100)));
  EXPECT_TRUE(registry.Add(MakeRecord(0x1100, 0x9100, 0x100)));
  EXPECT_TRUE(registry.Add(MakeRecord(0x1200, 0x9200, 0x100)));
  EXPECT_TRUE(registry.Add(MakeRecord(0x100, 0x80, 0x100)));
}

TEST(IpcMemoryRegistryTest, AddRejectsWrappingRange) {
  IpcMemoryRegistry registry;
  EXPECT_FALSE(registry.Add(MakeRecord(UINT64_MAX - 0x10, 0x8000, 0x100)));
}

TEST(IpcMemoryRegistryTest, ContainsAndRemove) {
  IpcMemoryRegistry registry;
  EXPECT_FALSE(registry.Contains(0x1000));
  EXPECT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));
  EXPECT_TRUE(registry.Contains(0x1000));
  EXPECT_FALSE(registry.Contains(0x1100));

  IpcMemoryRecord removed;
  EXPECT_TRUE(registry.Remove(0x1000, removed));
  EXPECT_EQ(0x8000u, removed.virt_start);
  EXPECT_FALSE(registry.Contains(0x1000));
  EXPECT_FALSE(registry.Remove(0x1000, removed));
}

TEST(IpcMemoryRegistryTest, TranslateWithinSingleMapping) {
  IpcMemoryRegistry registry;
  ASSERT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));

  uint64_t virt = 0;
  EXPECT_TRUE(registry.Translate(0x1000, 0x10, virt));
  EXPECT_EQ(0x8000u, virt);
  EXPECT_TRUE(registry.Translate(0x1080, 0x80, virt));
  EXPECT_EQ(0x8080u, virt);
  EXPECT_FALSE(registry.Translate(0x10f0, 0x20, virt));
  EXPECT_FALSE(registry.Translate(0x0ff0, 0x20, virt));
  EXPECT_FALSE(registry.Translate(0x1000, 0, virt));
}

TEST(IpcMemoryRegistryTest, TranslateRejectsCrossMapping) {
  IpcMemoryRegistry registry;
  ASSERT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));
  ASSERT_TRUE(registry.Add(MakeRecord(0x1100, 0x20000, 0x100)));

  uint64_t virt = 0;
  EXPECT_FALSE(registry.Translate(0x1080, 0x100, virt));
  EXPECT_TRUE(registry.Translate(0x1080, 0x80, virt));
  EXPECT_EQ(0x8080u, virt);
}

TEST(IpcMemoryRegistryTest, WithMappingInvokesCallbackUnderLock) {
  IpcMemoryRegistry registry;
  ASSERT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));

  uint64_t seen = 0;
  EXPECT_TRUE(registry.WithMapping(0x1010, 0x10, [&](uint64_t virt) {
    seen = virt;
    return true;
  }));
  EXPECT_EQ(0x8010u, seen);
  EXPECT_FALSE(
      registry.WithMapping(0x1010, 0x200, [&](uint64_t) { return true; }));
}

TEST(IpcMemoryRegistryTest, RemoveWaitsForInFlightWithMapping) {
  IpcMemoryRegistry registry;
  ASSERT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));

  std::promise<void> callback_entered;
  std::promise<void> release_callback;
  std::promise<void> remover_started;
  std::promise<void> remove_done;
  auto callback_entered_future = callback_entered.get_future();
  auto release_future = release_callback.get_future();
  auto remover_started_future = remover_started.get_future();
  auto remove_done_future = remove_done.get_future();

  std::thread reader([&]() {
    (void)registry.WithMapping(0x1000, 0x10, [&](uint64_t) {
      callback_entered.set_value();
      release_future.wait();
      return true;
    });
  });
  callback_entered_future.wait();

  std::thread remover([&]() {
    remover_started.set_value();
    IpcMemoryRecord record;
    (void)registry.Remove(0x1000, record);
    remove_done.set_value();
  });
  remover_started_future.wait();
  EXPECT_EQ(std::future_status::timeout,
            remove_done_future.wait_for(std::chrono::milliseconds(100)));

  release_callback.set_value();
  EXPECT_EQ(std::future_status::ready,
            remove_done_future.wait_for(std::chrono::seconds(5)));
  reader.join();
  remover.join();
}

TEST(IpcMemoryRegistryTest, TakeOtherOwnersKeepsCurrentTgid) {
  IpcMemoryRegistry registry;
  IpcMemoryRecord old_record = MakeRecord(0x1000, 0x8000, 0x100);
  old_record.owner_tgid = 100;
  IpcMemoryRecord new_record = MakeRecord(0x2000, 0x9000, 0x100);
  new_record.owner_tgid = 200;
  ASSERT_TRUE(registry.Add(old_record));
  ASSERT_TRUE(registry.Add(new_record));

  std::vector<IpcMemoryRecord> removed;
  registry.TakeOtherOwners(200, removed);
  EXPECT_EQ(1u, removed.size());
  EXPECT_EQ(0x1000u, removed[0].phys_start);
  EXPECT_TRUE(registry.Contains(0x2000));
  EXPECT_FALSE(registry.Contains(0x1000));
}

TEST(IpcMemoryRegistryTest, TakeAllDrainsRecords) {
  IpcMemoryRegistry registry;
  ASSERT_TRUE(registry.Add(MakeRecord(0x1000, 0x8000, 0x100)));
  ASSERT_TRUE(registry.Add(MakeRecord(0x2000, 0x9000, 0x100)));

  std::vector<IpcMemoryRecord> records;
  registry.TakeAll(records);
  EXPECT_EQ(2u, records.size());
  EXPECT_FALSE(registry.Contains(0x1000));
  EXPECT_FALSE(registry.Contains(0x2000));
}

#endif // MS_DEBUGGER

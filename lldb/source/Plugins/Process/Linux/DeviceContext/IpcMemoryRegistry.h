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
#ifndef liblldb_IPC_MEMORY_REGISTRY_H_
#define liblldb_IPC_MEMORY_REGISTRY_H_

#include <cstddef>
#include <cstdint>
#include <map>
#include <shared_mutex>
#include <vector>

namespace lldb_private {

struct IpcMemoryRecord {
  uint64_t phys_start = 0;
  uint64_t virt_start = 0;
  size_t size = 0;
  std::vector<char> key;
  int32_t owner_tgid = 0;
};

// Thread-safe mapping between the address reported by the runtime stub and
// the address returned by aclrtIpcMemImportByKey.
//
// Every IPC import has an independent virtual address, so a translation is
// only valid when the whole request is covered by a single mapping. WithMapping
// keeps the registry locked while the caller performs the memcpy, which also
// prevents RemoveIpcMemInfo from closing the import under an in-flight copy.
class IpcMemoryRegistry {
public:
  bool Add(const IpcMemoryRecord &record);
  bool Contains(uint64_t phys_start) const;
  bool Remove(uint64_t phys_start, IpcMemoryRecord &removed);
  // Returns true only when [phys_addr, phys_addr + size) is fully covered by
  // a single mapping.
  bool Translate(uint64_t phys_addr, size_t size, uint64_t &virt_addr) const;

  // Holds the shared lock while access(virt_addr) runs. Remove() needs the
  // exclusive lock, so it cannot close the mapping during an in-flight copy.
  template <typename Fn>
  bool WithMapping(uint64_t phys_addr, size_t size, Fn &&access) const {
    if (size == 0) {
      return false;
    }
    const uint64_t request_end = phys_addr + size;
    if (request_end < phys_addr) {
      return false;
    }
    std::shared_lock<std::shared_mutex> lock(m_mutex);
    auto it = m_records.upper_bound(phys_addr);
    if (it == m_records.begin()) {
      return false;
    }
    --it;
    const auto &record = it->second;
    if (phys_addr < record.phys_start ||
        request_end > record.phys_start + record.size) {
      return false;
    }
    return access(record.virt_start + (phys_addr - record.phys_start));
  }

  void TakeAll(std::vector<IpcMemoryRecord> &records);
  void TakeOtherOwners(int32_t new_tgid, std::vector<IpcMemoryRecord> &records);

private:
  mutable std::shared_mutex m_mutex;
  std::map<uint64_t, IpcMemoryRecord> m_records;
};

} // namespace lldb_private

#endif // liblldb_IPC_MEMORY_REGISTRY_H_
#endif // MS_DEBUGGER

/*
 * -------------------------------------------------------------------------
 * This file is part of the MindStudio project.
 * Copyright (c) 2026 Huawei Technologies Co.,Ltd.
 *
 * MindStudio is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 * -------------------------------------------------------------------------
 */

#ifdef MS_DEBUGGER
#ifndef ASCEND950DEVICECONTEXT_H
#define ASCEND950DEVICECONTEXT_H

#include "AclRuntime.h"
#include "DeviceContext.h"
#include "IpcMemoryRegistry.h"

namespace lldb_private {


class Ascend950DeviceContext : public DeviceContext {
public:
  Ascend950DeviceContext(const ::pid_t pid, const uint32_t device_id, const uint32_t virtual_device_id);
  ~Ascend950DeviceContext() = default;
  SocType GetSocType() override { return m_soc_type; }

  Status CheckRegisterAddr(CoreType core_type, uint64_t addr) const override;

  MemType GetStackMemType() const override;

  bool IsValidStack(lldb::addr_t addr, size_t size) override;

  Status InvalidInstrCache(const lldb::addr_t &addr,
      const InterruptPosInfo &pos_info, uint8_t redirect_ifu = 0) const override;

  Status GetDeviceInfo(DeviceInfo &device_info) override;

  Status Resume(const InterruptPosInfo &pos_info) const override;

  Status SingleStep(const InterruptPosInfo &pos_info) const override;

  Status SingleStep(const InterruptPosInfo &pos_info,
                    const std::vector<CoreInfo> &cores) const override;

  Status RemoveHardwareBreakpoint(
      lldb::addr_t addr, uint16_t stream_id, const InterruptPosInfo &pos_info) const override;

  Status SetHardwareBreakpoint(lldb::addr_t addr, uint16_t stream_id, const InterruptPosInfo &pos_info) const override;

  Status GetWarpsInfo(std::vector<WarpInfo> &warps_info, const InterruptPosInfo &m_pos_info) const override;
  Status GetWarpInfo(WarpInfo &info, uint16_t warp_id, const InterruptPosInfo &m_pos_info) const override;

private:
  SocType m_soc_type;
};

class Ascend950DTDeviceContext : public Ascend950DeviceContext {
public:
  Ascend950DTDeviceContext(const ::pid_t pid, const uint32_t device_id, const uint32_t virtual_device_id)
    : Ascend950DeviceContext(pid, device_id, virtual_device_id)
  {
    m_soc_type = SocType::ASCEND950DT;
  }
  ~Ascend950DTDeviceContext() override;

  virtual Status Init() override;
  size_t ReadGlobalMemory(lldb::addr_t addr, size_t size, void *data) override;
  size_t WriteGlobalMemory(lldb::addr_t addr, size_t size, const void *data) override;
  virtual void AddIpcMemInfo(lldb::addr_t addr, size_t size,
                             std::vector<char> key, int32_t tgid) override;
  virtual void RemoveIpcMemInfo(lldb::addr_t addr) override;
  void ClearIpcMappings(int32_t new_tgid) override;

private:
  void ClosePendingIpcMappings();
  void ClearAllIpcMappings();

  SocType m_soc_type;
  AclRuntime m_acl_runtime;
  IpcMemoryRegistry m_ipc_registry;
  std::vector<IpcMemoryRecord> m_pending_close;
};


} // namespace lldb_private

#endif //ASCEND950DEVICECONTEXT_H
#endif // #ifdef MS_DEBUGGER

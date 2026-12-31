# Dev Container Quick Guide

> **Truly ready to use out of the box**: zero manual configuration! **The first build takes 2 minutes** and is fully automatic. **Subsequent startups take 10 seconds** for fast work.

## 🛠️ Minimal Prerequisites

You do not need to manually configure a complex toolchain. Select one of the following basic environments based on the scenario:

| Solution | VS Code Installation | Docker Service | Applicable Scenario |
| :--- |:---------------------------------------------------------------------------------|:----------------------------------------------------------------------------| :--- |
| **Remote server (recommended)** | [VS Code](https://code.visualstudio.com/) + `Dev Containers` + `Remote - SSH` plug-ins | Docker service enabled on the Linux server | High-performance computing, releasing local resources |
| **Local PC** | [VS Code](https://code.visualstudio.com/) + `Dev Containers` plug-in | [Docker Desktop](https://www.docker.com/products/docker-desktop/) (Linux mode) | Standalone offline development |

> ⚠️ **Security note**: The default configuration enables host network mode and high privileges. Use it only in a trusted environment.

### Optional: Configure SSH Password-Free Login (Remote Server Solution Only, 10 Seconds)

To avoid frequent password input, paste and run the following script in Windows PowerShell, and follow the prompts to automatically complete the configuration:

```powershell
# 1. Enter the user name and IP address interactively
$ip = Read-Host "Enter the IP address of the remote server"
$user = Read-Host "Enter the user name of the remote server"

# 2. Define the local SSH-related paths
$sshDir = "$env:USERPROFILE\.ssh"
$pubKeyPath = "$sshDir\id_ed25519.pub"

# 3. Check whether a local public key exists; if not, generate one automatically
if (-not (Test-Path $pubKeyPath)) {
    Write-Host "No local public key detected. Generating an ed25519 key pair..." -ForegroundColor Yellow
    ssh-keygen -t ed25519 -C "mindstudio_devcontainer" -f "$sshDir\id_ed25519" -N '""'
    Write-Host "Key pair generated." -ForegroundColor Green
}

# 4. Upload the public key to the remote server
Write-Host "Uploading the public key to ${user}@${ip} ..." -ForegroundColor Cyan
Get-Content $pubKeyPath | ssh "${user}@${ip}" "mkdir -p ~/.ssh && chmod 700 ~/.ssh && cat >> ~/.ssh/authorized_keys && chmod 600 ~/.ssh/authorized_keys"
Write-Host "Public key uploaded. Password-free login is configured." -ForegroundColor Green
```

## 🚀 3 Steps to Start

1. **Open the project**: Open the code directory of this project in VS Code.
2. **Load the container**: Click the **`Reopen in Container`** prompt in the lower right corner (or run the command with the same name through `F1`).
3. **Start development**: After the container environment is initialized (when "READY" is printed in the displayed log), you can directly perform coding, compilation, unit testing, debugging, and merging.

## ⏱️ Automated Process and Time Consumption

After you start the Dev Container, the system **automatically completes the following environment configuration** without any manual intervention:

| Phase | Automated Task | First Time | Subsequent Startup | Experience |
|:--------------|:---------------------------------| :--- | :--- | :--- |
| **1. Environment pulling** | Pull the preset image and deploy VS Code Server | ~1 minute | 3 seconds | Transparent throughout |
| **2. Identity and mounting** | Mount the code directory (`/workspace`) and synchronize Git permissions | ~10 seconds | 3 seconds | Transparent throughout |
| **3. Toolchain loading** | Install Python plug-ins, Clangd, and other development tools in parallel | ~20 seconds | 3 seconds | Ready to use out of the box |
| **Total** | **Zero manual intervention, fully automatic readiness** | **⏱️ ~2 minutes** | **⚡ ~10 seconds** | **Configure once, stay efficient** |

> **Image note**: Because the MindStudio image creation process is complex and time-consuming, this solution **includes a pre-built image**. For image details, refer to the [MindStudio Unified Build Image Creation Guide](https://gitcode.com/Ascend/msot/blob/master/docs/zh/common/docker_image_build_guide.md).

## 🔨 Compilation and Unit Testing

After the environment is ready, select **`Terminal`** > **`Run Task`** on the VS Code menu bar to call the preset automated tasks:

| Task Name | Function |
| :--- | :--- |
| `Build: Release Mode` | Build the Release version. The output is generated in the `artifacts` directory. |
| `Test: Run Unit Tests` | Run all unit tests |
| `Clean: All Workspace` | Clear all build caches and temporary files in the workspace |

> *You can also directly run the `python3 build.py [test]` command in the terminal. Its function is the same as the Build/Test tasks above.*

## ♻️ Environment Restoration: No Worry About Damage

If the container environment becomes disordered or damaged during development, you do not need to rebuild it. Press `F1` and select **Dev Containers: Rebuild Container** to instantly obtain a new clean environment!

## ❓ FAQ

### 1. VS Code remote connection is stuck at "Waiting for port forwarding..."?

**Cause analysis**:
VS Code remote development depends on SSH port forwarding. If `sshd_config` on the server is too restrictive, or the remote VS Code Server component is abnormal, the connection hangs.

**Solution**:

1. **Check the SSH configuration on the server**

    - Edit `/etc/ssh/sshd_config` (root permissions required), and ensure that the following parameters are enabled:

        ```bash
        AllowTcpForwarding yes
        GatewayPorts yes
        X11Forwarding yes
        ```

    - **Key check**: Confirm that the `PermitOpen none` configuration does not exist. If it exists, comment it out (`#PermitOpen none`). Otherwise, all port forwarding is disabled.
    - Restart the SSH service: `sudo systemctl restart sshd`

2. **Clean up the remote VS Code Server**
    If the connection still fails after the configuration is correct, the server component may be damaged or the version does not match.
    - Run the following on the remote server: `rm -rf ~/.vscode-server`
    - Initiate the connection again. VS Code automatically redeploys the matching Server component.

### 2. After `.vscode/settings.json` is modified, `git pull` conflicts and cannot update?

**Cause analysis**:
To support personalized configuration, this file is marked as `skip-worktree`, and local modifications are not displayed in `git status`. When the remote end synchronously updates this file, Git refuses to overwrite the local content to prevent loss.

**Solution**:
Use the encapsulated command to update the code (**Note**: This operation overwrites the local content with the remote version. Back up in advance.):

```bash
git safe-pull
```

This command automatically processes the `skip-worktree` mark and the local stash. After the pull succeeds, the remote version is applied and the mark is restored. If the pull fails, the local modifications are retained in the stash to ensure data security.

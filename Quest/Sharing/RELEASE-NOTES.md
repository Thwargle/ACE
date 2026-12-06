# AC:Unreal / AC:VR v172

Windows, PC VR, Linux, Quest and the Android preview share version **2026.12.05.172**.

- The Windows client now includes the certificate bundle it uses to verify HTTPS downloads. This fixes Plugin Manager installs and updates that failed with libcurl error 60 when Windows lacked the issuer for GitHub's certificate.
- After updating from v170 or v171, open **Plugin Manager**, choose **Refresh**, and retry **Install** or **Update**. The installer preserves existing plugins and settings.
- On Android, long-press **AC:Unreal Mobile** and choose **Startup report** to copy the device details and recent game exits for support, even if the game closes before login.

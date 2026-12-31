# H6GG 8.0.0 release

H6GG is an arm64 build based on H5GG-Revamped. The package targets iOS 15.0 and was built with the iPhoneOS 15.6 SDK and Theos.

The runtime allowlist contains `com.test.h5gg` and the explicitly enumerated range `com.tencent.xin1` through `com.tencent.xin10000`. Other Bundle IDs remain blocked. `setTargetProc` accepts only the current process.

This release includes:

- `H6GG.dylib`
- `H6GG.plist`
- `com.test.h6gg_8.0.0_iphoneos-arm.deb`
- `SHA256SUMS.txt`

The floating button finds the key window from the foreground `UIWindowScene` and waits until a usable window exists. The menu panel adapts to screen dimensions, uses up to 90% of screen height, and scrolls the controls when needed. The bilingual UI is scaled to 1.3. The Search Number dialog includes an Unknown Value action alongside Cancel and Search. Chinese change filters are shown below the main controls as 未变化, 已变化, 变大, and 变小. Unknown scans sample evenly when the candidate count exceeds 250,000; later filters apply to the sampled set. The package must still be confirmed on the authorized iOS test devices.

Build from `H5GG-Revamped` with `THEOS=/path/to/theos make package`.
## Search modes

The Search Number dialog exposes exact-value search, unknown-value initial scans, and the change filters 未变化, 已变化, 变大, and 变小. All five actions sit below the numeric value field without a dialog scrollbar. Auxiliary controls and result sorting are grouped together with Chinese labels. HTML overlays use a shared high stacking layer; native JavaScript dialogs temporarily suspend the floating menu's front timer so they remain visible above it. If the selected memory range contains more than 250,000 aligned candidates, the scan keeps a uniformly spaced sample capped at 250,000 and reports that to the user. Change filters then refine that initial candidate set.


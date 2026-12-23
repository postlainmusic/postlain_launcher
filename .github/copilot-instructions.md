# Hướng dẫn cho Copilot — POSTLAIN

## 0. Quy tắc làm việc bắt buộc

- Giao tiếp, giải thích, báo cáo lỗi và viết tiêu đề/mô tả Pull Request bằng **tiếng Việt**.
- Đọc file này trước mỗi nhiệm vụ. Chỉ đọc thêm tài liệu và source liên quan trực tiếp (PHD và `*_RULES.md` của thành phần đang sửa, header ABI, `CMakeLists.txt` liên quan).
- Tuân thủ `docs/rules/AGENT_RULES.md` và `docs/rules/PROJECT_RULES.md`. Không tự ý thay đổi kiến trúc, ABI, dependency direction hoặc phạm vi đã được owner phê duyệt.
- Ưu tiên tái sử dụng thành phần hiện có (Foundation, Controller, Platform, Experience, Framework, SDK); không nhân bản logic.
- Tối ưu build, runtime, bộ nhớ và token: không thêm thread, polling, telemetry, mạng hay allocation ẩn trên hot path.
- Chỉ build/test thành phần bị ảnh hưởng và tận dụng cache (ccache, CMake build dir). Không chạy full build khi không cần.
- Chỉ tạo APK khi người dùng yêu cầu rõ ràng (xem mục 5).
- Không dùng placeholder, không tuyên bố "hoàn thành", "đạt", "pass" hoặc "tương thích thiết bị" khi chưa có bằng chứng (lệnh đã chạy, kết quả CTest/CI, log thiết bị). Ghi rõ phần nào chưa kiểm chứng.
- **Định nghĩa hoàn thành (Owner override 2026-12-23):** Khi hoàn thành thay đổi code ảnh hưởng APK/Product/Core, **luôn chủ động bump version (khi cần), commit và push lên `main` kèm `[official-android]`** để kích hoạt CI/CD mà không hỏi lại. **Không kết thúc công việc** cho đến khi APK đã build thành công, vượt qua qualification và được `release_cd.yml` xuất bản lên web tải về (hoặc gặp blocker bên ngoài đã xác minh như approval gate/missing secret).
- Khi kiến trúc, ABI, quy ước hoặc quy trình build thay đổi, cập nhật file này và PHD/rules liên quan trong cùng PR.

## 1. Tổng quan và trạng thái hiện hành

POSTLAIN là hệ sinh thái launcher native, Android-first, C++20 là lõi chung, giao diện kết hợp Experience Engine tự phát triển với lớp Android Odyssey độ phân giải cao (hybrid). Trạng thái (theo `PHD.md`, `product/IMPLEMENTATION_TRACKER.md`, `PLOG.md`):

- Có các thư viện native độc lập: Foundation, Controller, Platform Runtime, Experience Kernel, Technology Bridge, Composition Runtime; cùng 33 Framework domain theo `CMakeLists.txt`.
- Product Layer Android đang ở **1.0.154** (`product/android/`: Odyssey Home, Discovery, Studio, Friends client, sign-in surface sync); Windows đang ở mức target phát triển cục bộ (`product/windows/`, `tools/windows_creator/`).
- Chuẩn UX/UI tối cao hiện hành: `docs/ux/POSTLAIN_UX_UI_FOUNDATION.md` và `docs/ux/UI_SEMANTIC_CONTRACT.md` (hai mode bền vững **Console** và **Personal**; Cinema/Music gom vào **Studio**).
- Chưa có bằng chứng kiểm thử đầy đủ trên thiết bị vật lý TECNO KL7 cho các bản mới; không khẳng định đã nghiệm thu thiết bị nếu không có log/ảnh thực tế.

## 2. Tech stack và thư viện

| Lớp | Công nghệ đang dùng | Nguồn |
|---|---|---|
| Native core | C++20 static libraries; public ABI C99 (`plf_*`, `plf_get_api`) | `foundation/abi/`, `CMakeLists.txt` |
| Build | CMake ≥ 3.21, Ninja và ccache (CI), `include(CTest)` | `CMakeLists.txt`, `.github/workflows/build_apk.yml`, `.github/workflows/qualification.yml` |
| Cảnh báo | `-Wall -Wextra -Wpedantic -Werror` (GCC/Clang), `/W4 /permissive-` (MSVC) | `foundation/CMakeLists.txt`, `product/application/CMakeLists.txt` |
| Android product | Java `PostlainActivity`, JNI (`product_android.cpp`), NDK 27.2.12479018, AGP 8.7.3, compileSdk 35, minSdk 26, targetSdk 34, chỉ `arm64-v8a` | `product/android/build.gradle`, `product/android/src/main/java/com/postlain/launcher/PostlainActivity.java` |
| Render Product | CPU RGBA8 Composition ghi vào `ANativeWindow` (lock/unlockAndPost) | `product/android/PHD.md`, `product/android/ANDROID_PRODUCT_RULES.md` |
| Render GPU | Vulkan (`vulkan/vulkan.h`), SPIR-V shaders `scene.vert`/`scene.frag`, Vulkan WSI qua Technology Bridge | `experience/bridge/`, `experience/bridge/shaders/` |
| Âm thanh/Input | AAudio (`aaudio/AAudio.h`), Android input qua NativeActivity | `experience/bridge/`, `platform/adapters/android/` |
| Platform adapter | Chỉ Android SDK/NDK công khai (`android/native_window.h`, `android/log.h`) | `platform/adapters/android/ANDROID_ADAPTER_RULES.md` |
| Framework UI/state | Composition public API; state revisioned (compare-and-swap, tối đa 64 bản ghi) trong Experience Kernel; Framework data/information/settings | `framework/ui/UI_RULES.md`, `experience/EXPERIENCE_RULES.md`, `framework/data/DATA_RULES.md` |
| Backend (chưa triển khai) | JavaScript/ESM Pages-compatible functions, SQL migration (D1) | `framework/ecosystem/backend/` |
| Tooling | Python 3 standard library | `tools/automation/`, `tests/engineering_quality/` |

Không có manifest quản lý package (vcpkg, Conan, npm, Cargo). Không thêm dependency bên thứ ba khi NDK/SDK/CMake có thể đáp ứng; nếu cần, phải có lý do đo lường được và được owner phê duyệt.

## 3. Kiến trúc và cấu trúc thư mục

Luồng phụ thuộc một chiều: **EE → Platform → Controller → Foundation**; Framework nằm trên các target Core/EE và không được đảo chiều.

| Thư mục | Trách nhiệm |
|---|---|
| `foundation/` | Mechanism portable: task FIFO/worker có giới hạn, event, buffer, config, service registry, logging. Không chứa quyết định policy. |
| `controllers/` | Master, Lifecycle, Capability, Policy, Resource, recovery. Quyết định chính sách. |
| `platform/` | Quan sát host/OS, adapter Android/host, bridge sang Controller qua ABI công khai. Không có thread/monitor ẩn. |
| `experience/` | `abi/` (Kernel 1.1), `src/`, `bridge/` (Technology Bridge 1.3), `composition/` (Composition 1.1, SDK), `tests/`. |
| `framework/` | Framework Group 1 và 2 (`application`, `ui`, `navigation`, `settings`, `data`, `ecosystem/*`, ...). Mỗi domain có ABI và PHD riêng. |
| `product/` | `application/` (Product context trên Framework) và `android/` (Developer Preview). Logic riêng sản phẩm chỉ nằm ở Product Layer. |
| `sdk/cpp/` | SDK C++ header-only chỉ gọi C ABI công khai. |
| `contracts/modules/` | Module descriptor và callback. |
| `tests/engineering_quality/`, `tools/automation/` | Kiểm tra governance offline; `ci_plan.py`, `dependency_guard.py`, `repository_intelligence.py`. |
| `tools/windows_diagnostic/` | Chẩn đoán Windows, chỉ dùng cho owner. |
| `docs/`, `PLOG.md` | Quy tắc, ADR, lịch sử kỹ thuật, tiến độ Framework. |
| `assets/`, `feedback/`, `driver_build_only/` | Lưu trữ được bảo vệ; không phải dependency build. Không sửa trừ khi được yêu cầu. |

## 4. Quy ước code, ABI và tài nguyên

- **Ngôn ngữ/ABI:** Ranh giới binary là C99 với opaque handle, mã trạng thái fixed-width, version negotiation và `struct_size`. Không truyền STL, exception hay object C++ qua ABI.
- **ABI append-only:** Chỉ thêm function pointer/field ở cuối bảng; giữ nguyên prefix và hành vi cũ. Layout hoặc lifetime bị phá vỡ cần major version và kế hoạch migration. Cập nhật version trong header và PHD khi thay đổi.
- **Namespace/tên:** Prefix ABI `plf_` (Foundation); target CMake `postlain_<thành_phần>`, alias `postlain::<tên>`; Java/Kotlin package `com.postlain.launcher`.
- **Format:** `.clang-format` (LLVM, 4 space, tối đa 100 cột, `BreakBeforeBraces: Attach`); `.editorconfig` (UTF-8, LF, final newline, YAML/JSON 2 space). Markdown không trim trailing whitespace.
- **Comment:** Chỉ comment khi cần làm rõ logic; không chú thích hiển nhiên.
- **Tài nguyên và vòng đời:**
  - Callback user pointer, service object và buffer do caller sở hữu; phải sống qua mọi lần gọi đang chờ.
  - Không destroy context từ callback hoặc task; destruction phải được đồng bộ bên ngoài.
  - Worker tạo lazy, retire sau grace period; không tạo thread ngầm. Experience hot path không cấp phát C++ heap.
  - Trên Android: `ANativeWindow` chỉ được release sau khi Experience detach surface; start ở `surfaceChanged` khác 0, không ở `surfaceCreated`.
  - Tất cả gọi Product Host/Experience/UI/Surface phải serialize trên owner thread.
- **Dependency:** Chỉ đi theo luồng phụ thuộc ở mục 3; include từ layer cao không được xuất hiện ở layer thấp (kiểm bằng `dependency_guard.py`).
- **Quyền và privacy:** Không root, không đọc interface vendor riêng, không quét storage tự động, không thêm permission hoặc service mạng ngầm.
- **Trạng thái cần giữ tách biệt:** Preference cục bộ không được dùng làm identity hoặc entitlement.

## 5. Build, test, cache và qualification

**Gate hiện hành:** Trước khi chạy build/test, đọc mục mới nhất trong `docs/rules/AGENT_RULES.md`. Trong giai đoạn source-first của Framework, các bước build/test/CI bị hoãn trừ khi owner yêu cầu hoặc gate đã kết thúc.

Lệnh chuẩn (theo `README.md`), chỉ dùng khi cần:

```sh
cmake -S . -B out/core -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build out/core --parallel --target <target_bị_ảnh_hưởng>
ctest --test-dir out/core --output-on-failure -R <regex>
python3 -m unittest discover -s tests/engineering_quality -v
python3 tools/automation/dependency_guard.py --repo . --json
python3 tools/automation/repository_intelligence.py --repo . --all --json
```

- **Chọn target:** Dùng `python3 tools/automation/ci_plan.py --repo . --base <base> --head HEAD` để xác định target và test bị ảnh hưởng. Đầu vào không rõ sẽ kích hoạt full qualification.
- **Cache:** CI dùng `ccache` và cache key theo `CMakeLists.txt` cùng source native. Cache chỉ là tối ưu, không phải bằng chứng kết quả.
- **Build độc lập:** Mỗi target native build độc lập; không gộp thành một binary.
- **Số lượng test:** Số CTest trong `CMakeLists.txt` là số đăng ký, không phải kết quả PASS.
- **Sanitizer:** `build_apk.yml` hiện chưa chạy ASan/UBSan/TSan. Chỉ chạy khi được yêu cầu hoặc khi kiểm tra concurrency/bộ nhớ là cần thiết, và ghi rõ đó là bước bổ sung ngoài CI.
- **Qualification:** Tách bằng chứng khỏi phạm vi source. Không gộp "source implemented" với "verified" hoặc "accepted".
- **Dọn dẹp:** Xóa thư mục build tạm không cần; không commit `out/`.

## 6. Workflow CI và APK

- Workflow thường trực: `build_apk.yml` (qualification chọn lọc, APK chỉ khi được yêu cầu) và `qualification.yml` (qualification dùng chung, chỉ `workflow_dispatch`, không APK).
- **CI/CD tự chủ (owner đã ủy quyền):** agent được tự tạo, chỉnh sửa, kích hoạt và theo dõi workflow kiểm thử trong repository; ưu tiên tái sử dụng `qualification.yml` trước khi tạo workflow mới. Workflow tạm phải xóa trước khi hoàn tất PR.
- Chạy qualification: `gh workflow run qualification.yml --ref <branch> -f scope=<changed|governance|host|android|all> -f base=origin/main`; theo dõi bằng `gh run list` / `gh run watch` / `gh run view --log-failed`; sửa lỗi tại nguyên nhân gốc rồi chạy lại. `scope=changed` bỏ qua thành phần không đổi; host dùng ccache. Android job chỉ `assembleDebug` để biên dịch Java/JNI arm64, **không upload APK**.
- `workflow_dispatch` chỉ chạy được workflow đã tồn tại trên default branch; workflow mới phải được merge vào `main` (owner) trước khi dispatch theo branch.
- Ranh giới: không mở rộng quyền `GITHUB_TOKEN` (giữ `contents: read`), không tắt kiểm tra bảo mật, không vượt qua approval gate. Run kích hoạt bởi push của Copilot actor có thể ở `action_required` (cần owner "Approve and run"); khi gặp, báo đúng nguyên nhân. Cấu hình hợp lệ giảm thao tác thủ công: Settings → Actions → General → "Fork pull request workflows"/"Approval for running workflows from contributors" chỉnh theo chính sách của owner, hoặc dùng `workflow_dispatch` thay cho trigger `push`.
- Trigger tự động: push lên `main` (bỏ qua `*.md`, `assets/`, `feedback/`, `driver_build_only/`).
- APK chỉ build khi: `workflow_dispatch` với `build_apk: true`, hoặc commit message chứa `[build-apk-once]`. **Không thêm `[build-apk-once]` khi chưa được yêu cầu.**
- APK hiện tại là fixture chẩn đoán KL7 (`platform/tests/kl7/`), không phải Launcher. Không gọi là bản phát hành.
- Không publish preview, không deploy Cloudflare, không mutate dịch vụ production khi không có yêu cầu rõ ràng.

## 7. Tài liệu chính thức

| Tài liệu | Mục đích |
|---|---|
| `docs/rules/AGENT_RULES.md` | Quy trình AI, gate hiện hành (ưu tiên cao nhất cho nhiệm vụ) |
| `docs/rules/PROJECT_RULES.md` | Ranh giới dự án, phạm vi đã phê duyệt |
| `PHD.md` (gốc) | Bản đồ repository, số liệu ABI/CTest sinh từ CMake |
| `docs/CHATGPT_CONTEXT_INDEX.md` | Index ngữ cảnh hiện tại và nguồn gốc bằng chứng |
| `docs/architecture/decisions/` | ADR 0001–0022 |
| `docs/framework/ARCHITECTURE.md`, `docs/framework/MASTER_PROGRESS.md` | Kiến trúc Framework và tiến độ domain |
| `README.md` | Phạm vi Foundation/Controller/Platform và lệnh build |
| `VISION.md` | Tầm nhìn sản phẩm (tham khảo, không phải đặc tả kỹ thuật) |
| `docs/guides/launcher-design.md` | Blueprint lịch sử, chỉ tham khảo; phải nhường cho kiến trúc hiện hành |
| `PLOG.md` | Lịch sử kỹ thuật theo ngày |
| `*/PHD.md`, `*_RULES.md` | Quy tắc và bản đồ của từng thành phần |

Khi tài liệu mâu thuẫn, ưu tiên: `docs/rules/AGENT_RULES.md` → `docs/rules/PROJECT_RULES.md` → PHD và `*_RULES.md` của thành phần → ADR mới nhất. Hỏi owner khi vẫn còn mâu thuẫn.

## 8. Pull Request

- Tiêu đề và mô tả bằng tiếng Việt.
- Không có template PR trong repository; mô tả nêu: mục tiêu, phạm vi file, lệnh đã chạy và kết quả, phần chưa kiểm chứng.
- Không tự merge. Không force-push vào `main`.

## 9. Quy tắc tự chủ lâu dài (owner đã ủy quyền)

- Khi branch/PR trước đã merge hoặc bị xóa: tự tạo branch mới từ `origin/main`, giữ các commit cần thiết và mở PR mới; không hỏi owner.
- Tự tạo, kích hoạt, theo dõi và sửa workflow kiểm thử trong phạm vi quyền (ưu tiên `qualification.yml`). Khi GitHub yêu cầu owner phê duyệt, nêu link run và tiếp tục các việc độc lập.
- Không dừng toàn bộ nhiệm vụ vì blocker cục bộ (thiếu SDK, approval gate): làm tiếp phần độc lập, ghi blocker chính xác vào tracker.
- Đọc đầy đủ kết quả kiểm thử và exit code trước khi kết luận; không đánh giá PASS từ đầu ra bị cắt.
- Không hỏi owner các quyết định kỹ thuật đã ủy quyền; chỉ hỏi khi liên quan kiến trúc/ABI/phạm vi ngoài phê duyệt, bảo mật, hoặc dịch vụ production.
- Test cần `git commit` trong repo tạm phải tắt ký bằng `-c commit.gpgsign=false` ở chính lệnh đó; không đổi cấu hình bảo mật của repository chính.
- Sanitizer cục bộ: cấu hình CMake riêng với `-fsanitize=address,undefined` hoặc `-fsanitize=thread`, `ctest` toàn bộ.

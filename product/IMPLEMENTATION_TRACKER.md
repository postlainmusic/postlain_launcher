# POSTLAIN Product Layer Implementation Tracker

Nguồn tiến độ bền vững giữa các phiên. Nguồn yêu cầu: `docs/MASTER_BLUEPRINT.md` v1.1 và `docs/ECOSYSTEM_MASTER_BLUEPRINT.md` v1.0 tại commit `7b9d831871b740e8ac2c9b20d046837917df9ef4` (truy xuất bằng `git show 7b9d831:docs/MASTER_BLUEPRINT.md`), cùng directive Product Layer của owner. Không suy diễn yêu cầu ngoài các nguồn này.

## Trạng thái
- `PENDING`: chưa có source hoàn chỉnh.
- `PARTIAL`: có một phần source nhưng chưa phủ đủ hành vi/contract của yêu cầu.\n- `IMPLEMENTED`: source đã phủ contract khả thi trong phạm vi hiện tại, chưa đủ bằng chứng nghiệm thu kỹ thuật.
- `VERIFIED`: tiêu chí nghiệm thu kỹ thuật đạt, có bằng chứng ghi ở cột Evidence (lệnh/CI). Chỉ trạng thái này được tính vào tỷ lệ.
- `BLOCKED`: bị chặn bởi yếu tố ngoài (OAuth, backend, thanh toán, thiết bị, pháp lý); ghi rõ blocker.

Nghiệm thu thiết bị vật lý (TECNO KL7) tách riêng: **NOT RUN** cho mọi mục. Tỷ lệ chỉ tính `python3 tools/automation/product_tracker.py`.

## Quy ước tiếp tục phiên
Đọc file này trước; không quét lại repo, không làm lại mục VERIFIED. Làm mục PENDING/IMPLEMENTED theo cột Depends. Cập nhật tracker trong cùng commit với source.

## Checkpoint
Xem mục cuối file.

## Yêu cầu

| ID | Yêu cầu (nguồn) | Status | Depends | Source | Evidence / Blocker |
|---|---|---|---|---|---|
| PF-01 | Application Bootstrap, Context, Host Services (directive A) | VERIFIED | - | product/application/{application_context,host_services,native_application_host}.cpp | VERIFIED host: postlain_product_bootstrap + foundation_qualification (16 bootstrap lỗi rollback sạch); ASan/UBSan/TSan 84/84 PASS (commit 689fe42) |
| PF-02 | Lifecycle, Session, Surface, Frame (MB 24, ANDROID_PRODUCT_RULES) | VERIFIED | PF-01 | product/application/experience_session.cpp, product/android/src/main/cpp/product_android.cpp | VERIFIED: CI run 47665360751 android BUILD SUCCESSFUL (Java+JNI arm64 link, commit 4ed89da) + host lifecycle_stress. Chạy trên thiết bị: NOT RUN |
| PF-03 | Resource/Memory/Thread bounded, không thread ẩn (MB 24, 29.3) | VERIFIED | PF-01 | product/application/*, ContentLibrary bounded 256 | VERIFIED host: lifecycle_stress (8×200 chu kỳ), foundation_qualification (4 thread owner-per-host), ASan/UBSan/TSan 84/84 PASS |
| PF-04 | State, Navigation, Configuration (MB 28.2) | VERIFIED | PF-01 | product/android/src/main/cpp/product_android.cpp (pfn routes) | VERIFIED: CI host 84/84 gồm postlain_framework_navigation_contract_test và postlain_framework_settings_contract_test (run 47665360751). Route/state trong product_android.cpp chỉ kiểm qua Android build, không host test |
| PF-05 | Device Adaptation: Personal/Console, responsive (MB 28.1) | VERIFIED | PF-04 | product/application/layout.cpp | VERIFIED host: postlain_product_shell (layout Personal/Console, responsive); CI 84/84 (run 47665360751) |
| PF-06 | Error recovery, fault isolation, diagnostics (MB 28.15, 11) | VERIFIED | PF-01 | product/application/recovery.{hpp,cpp}, PostlainActivity.fail() | VERIFIED host: postlain_product_recovery + foundation_qualification (10000 fault, ledger bounded); ASan/UBSan/TSan PASS. Hiển thị Android chưa kiểm |
| PF-07 | Persistence cục bộ có version, rollback dữ liệu hỏng (MB 08) | VERIFIED | PF-01 | product/application/content_library.cpp | VERIFIED host: foundation_qualification (mọi cắt/đảo byte: từ chối nguyên tử, không mất dữ liệu; 256 entries); ASan/UBSan/TSan PASS. Android prefs chưa CI |
| PF-08 | Security/privacy: SAF, không quét, least privilege (MB 07, ECO 2) | VERIFIED | - | content_library.cpp (chỉ content://), PostlainActivity.java | VERIFIED: AndroidManifest chỉ khai báo VIBRATE (quyền thường, cho rung phản hồi PX-11); SAF ACTION_OPEN_DOCUMENT + takePersistableUriPermission (PostlainActivity.java:225,239); content_library.cpp:64 chỉ nhận content://; không có mã quét storage (grep); foundation_qualification từ chối file:// |
| PF-09 | Integrated Qualification (CI host + Android) | VERIFIED | - | - | VERIFIED: CI run 47665360751 (commit 4ed89da): plan/governance/host/android đều success; host 84/84; android BUILD SUCCESSFUL; không APK |
| PF-10 | Readiness gate: boot vào Home chỉ khi thành phần critical sẵn sàng (MB 26.2-3) | VERIFIED | PF-01 | product/application/readiness.{hpp,cpp}, nativeFrame gate | VERIFIED host: postlain_product_recovery (ReadinessGate timeout/mark/clear); Android nativeFrame gate chưa CI |
| PF-11 | Activity Orchestration/Seamless Activity Transition (MB 25.7, 26.15) | VERIFIED | PF-02 | framework/activity | VERIFIED framework: postlain_framework_activity_contract_test (CI 84/84, run 47665360751). Chuyển cảnh trên thiết bị: NOT RUN |
| PF-12 | Intelligent Recovery Experience (MB 28.15) | VERIFIED | PF-06 | recovery.cpp user_message, PostlainActivity.fail(), library_backup | VERIFIED host: recovery_test (user_message không chứa status code); chưa kiểm trên thiết bị |
| PX-01 | Signature Boot + Splash (ECO 2, MB 26.2) | IMPLEMENTED | PF-10 | - | Host: postlain_product_experience_flow (BootPresentation: splash bỏ qua được, Preparing không có %, Enter chỉ khi Ready, timeout → Recovery). Frame loop gọi boot.update; chime phát khi cold boot, dừng khi có input. Splash hình ảnh P/âm thanh nhận diện trên thiết bị: NOT RUN |
| PX-02 | Intelligent Onboarding, có skip (MB 26.1) | PARTIAL | PF-07 | product_android.cpp (màn Explore preview, không persisted) | Cá nhân hóa: chế độ, UI scale, giảm chuyển động, tương phản cao lưu prefs (accessibility PACC1 + PMODE1). Settings Personal/Console dùng chung settings_model (host: experience_settings_test). Chưa có accent/wallpaper/theme |
| PX-03 | POSTLAIN ID bắt buộc ở lần dùng đầu + kích hoạt (ECO 6) | BLOCKED | PF-07 | - | Cổng POSTLAIN ID đã có (experience_contract.hpp IdentityGate, test fake provider PASS). Production dùng UnconfiguredIdentityProvider → không mở khóa. Bỏ đường 'Explore preview' bypass. Blocker: backend/OAuth chưa tồn tại |
| PX-04 | Personal Mode và Console Mode (directive B) | IMPLEMENTED | PF-05 | layout.cpp, product_android.cpp | Chuyển chế độ thủ công trong Settings và Home, khóa xoay màn (Java), layout Mode tường minh (shell_test). Điều khiển trên thiết bị: NOT RUN |
| PX-05 | Adaptive Cinematic Home, nút Continue (MB 28.3) | PARTIAL | PF-04, PF-07 | product_android.cpp | Hero Home dùng gradient điện ảnh theo palette duyệt. Artwork thích ứng theo nội dung: CHƯA CÓ nguồn artwork trong Library (không giả dữ liệu) |
| PX-06 | Design System, Visual DNA, tokens (MB 22, 27) | PARTIAL | - | - | Palette duyệt (#050509, #2358E8, #6938EF) trong design_tokens.hpp; scene dùng kDeepBlack và cinematic_gradient (host: experience_flow_test). Typography/design system đầy đủ: chưa |
| PX-07 | Responsive layout, typography, iconography | PARTIAL | PF-05 | layout.cpp | Typography/icon chưa |
| PX-08 | Navigation, interaction, focus, controller contract (ECO 2) | IMPLEMENTED | PF-04 | product_android.cpp | L1/R1: trang trước/sau; L2/R2: trang đầu/cuối trong Library; B: quay lại; Y/Search: chưa có chức năng tìm kiếm (host: experience_settings_test mapping) |
| PX-09 | Motion, animation, transition, reduced motion (MB 27.6) | PARTIAL | PX-06 | - | Chính sách Adaptive Motion (motion_duration_ms, reduced motion → 0, không chặn input) host-tested. Animation renderer chưa nối (cần Experience motion API) |
| PX-10 | Procedural Sonic Engine (MB 27.8) | PARTIAL | PX-06 | - | Chime nhận diện tổng hợp cục bộ (sonic.cpp, host-tested: xác định, biên độ giới hạn, fade). Phát bằng AudioTrack ở cold boot (Java playChime). Sonic engine thích ứng theo ngữ cảnh: chưa. Phát trên thiết bị: NOT RUN |
| PX-11 | Haptic (MB 23) | IMPLEMENTED | PF-02 | - | Rung 12 ms khi kích hoạt (Java pulse, VIBRATE permission). Trên thiết bị: NOT RUN |
| PX-12 | Accessibility: contrast, scale, reduced motion, parity (MB 28.13) | IMPLEMENTED | PF-04 | product_android.cpp (high contrast); application/accessibility.{hpp,cpp}, layout.cpp (ui_scale) | Settings: tương phản cao (Framework settings), UI scale 100/115/130%, giảm chuyển động; ảnh hưởng layout (host: shell_test, experience_settings_test). Điều chỉnh trên thiết bị: NOT RUN |
| PX-13 | Input-mode adaptation touch/gamepad/keyboard (MB 21) | IMPLEMENTED | PX-08 | application/input_mode.{hpp,cpp} | Host: identify_controller + enter/confirm prompt (postlain_product_experience_contract). Nối input Android: nativeInputSource. Mapping thiết bị thật: NOT RUN |
| PX-14 | Intelligent Discovery tips (MB 28.14) | IMPLEMENTED | PX-02 | - | Tip table theo ngữ cảnh, mỗi tip một lần (host: experience_flow_test), hiện trên Home, bấm để ghi nhận đã xem. Chưa lưu qua khởi động lại |
| PF-13 | Original metallic P asset bảo toàn (MB 23) | VERIFIED | - | assets/branding/appicon.png | VERIFIED: assets/branding/appicon.png blob 50bc3bf không đổi từ khi thêm vào repo (git rev-parse), PNG 1024×1024 RGBA. Dùng trong render thuộc PX-01/PX-06 (không thuộc Foundation) |
| PT-01 | Universal Library: nguồn được cấp phép, thêm/xóa, không quét (MB 25.5) | PARTIAL | PF-07 | content_library.cpp, product_android.cpp | CTest host; Android CI chưa |
| PT-02 | Library search/sort/filter trên nội dung thật (MB 28.10) | PARTIAL | PT-01 | content_library.cpp, universal_search.cpp, product_android.cpp | Search UI + filtered pagination/activation implemented; qualification pending |
| PT-03 | Continue Session / resume (MB 25.5, 28.12) | PARTIAL | PT-01 | content_library.cpp, session_state.cpp | Versioned resumable target/kind/position state model added; Android/player/game/workspace lifecycle wiring still required |
| PT-04 | Gaming Experience / Game Hub (MB 28.7) | PARTIAL | PT-01 | gaming.cpp, product_android.cpp | Basic authorized-game surface exists; installed-game discovery, metadata/runtime confirmation and real hub behavior incomplete |
| PT-05 | Intelligent Game Launch / Quick Play (MB 26.6) | PARTIAL | PT-04 | gaming.cpp, product_android.cpp | Recent authorized entry launch exists; capability/runtime-aware launch policy and session lifecycle incomplete |
| PT-06 | Adaptive Gaming Overlay (MB 26.7) | IMPLEMENTED | PT-04 | gaming.hpp, product_android.cpp, PostlainActivity.java | Explicit user-controlled Android overlay permission + Product capability/protected-content gate; unsupported contexts fail closed; device validation pending |
| PT-07 | POSTLAIN MEDIA (Cinema + Music) (MB 26.8) | PARTIAL | PT-01 | spaces.cpp, product_android.cpp | Authorized media catalog + external Android handler only; owned Cinema/Music playback experience and resume incomplete |
| PT-08 | Productivity Workspace (MB 26.12) | PARTIAL | PT-01 | spaces.cpp, product_android.cpp | Authorized document list/recent/external activation only; workspace orchestration incomplete |
| PT-09 | Technology Center (MB 25.3) | PARTIAL | PF-04 | technology_center.hpp, product_android.cpp | Automatic/Advanced/Expert + truthful availability snapshot model added; PRL adapter/UI integration still required; GPU utilization intentionally unavailable |
| PT-10 | Universal Hub (MB 28.5) | PARTIAL | PF-04 | universal_hub.cpp, product_android.cpp | Capability-sensitive action model added; in-app overlay/context integration still required |
| PT-11 | Intelligent Settings: registry, search, profile, undo (MB 28.6) | PARTIAL | PF-07 | framework/settings, settings_model.cpp, product_android.cpp | Shared Personal/Console model, persisted profile values, one-step bounded undo; qualification pending |
| PT-12 | Universal Search nội dung+settings+actions (MB 28.10) | PARTIAL | PT-02, PT-11 | universal_search.cpp, product_android.cpp, PostlainActivity.java | Bounded content/settings/action search + Android query input + activation; qualification pending |
| PT-13 | Smart Notifications (MB 28.11) | PARTIAL | PF-11 | notification_center.cpp, PostlainActivity.java | Bounded/coalescing/read/quiet/interruption model + consent-aware Android delivery exist; native/UI center integration still required |
| PT-14 | Module Management và Update (MB 25.4) | PARTIAL | PF-01 | framework/module, update_policy.cpp, ecosystem_distribution | Signed trust/update planning exists; Product module-management surface, dependency/install/rollback orchestration incomplete |
| PT-15 | Update channels Stable/Beta/Experimental (MB 30.4) | IMPLEMENTED | PT-14 | update_policy.cpp | Local channel selection/filter + signed install planning; release backend remains external deployment dependency |
| PT-16 | Offline entitlement lease (ECO 6) | BLOCKED | PF-07 | entitlement.cpp, ecosystem_trust | Client accepts only provider-verified session/entitlement and Framework expiry/revocation; production issuance/crypto/secure-storage provider requires real backend/platform integration |
| PT-17 | Continuity (phone-as-controller, handoff) (MB 25.9) | BLOCKED | PT-16 | - | Cần mạng/backend, thiết bị thứ hai |
| PT-18 | Adaptive Sharing (MB 25.10) | BLOCKED | PT-16 | - | Cần backend identity |
| PT-19 | Creator Intelligence add-on (MB 26.11) | BLOCKED | PT-07 | - | Add-on thương mại chưa định phạm vi |
| PT-20 | Commerce/POSTCOIN/LOSTPAIN (ECO 7-8) | BLOCKED | PT-16 | - | Cấm giao dịch tài chính khi chưa cấp quyền |

## Checkpoint
- Đã hoàn thành: truy xuất Blueprint, tracker, phân loại 3 lỗi engineering quality (môi trường: `commit.gpgsign` trong sandbox; 36/36 OK khi tắt ký), PF-06/PF-10/PF-12 source + host test, thư viện nội dung và layout.
- Đang thực hiện: PF-09 — chờ Android CI. Workflow tạm cần owner bấm "Approve and run" (run bị `action_required`); không tự duyệt được.
- Tiếp theo: nối PX-12/PX-13 vào Java/JNI + Settings → PT-11 (settings registry) → PT-12 (search) → PT-16 (lease).
- Phase 01 (phiên 2026-12-06): PR #27 đã MERGED (ddff99a), nhánh `feat/product-layer-complete` không còn; tiếp tục trên nhánh worktree `laughing-couscous`, cần owner chỉ định PR mới. Host: 4/4 CTest product PASS (thêm lifecycle_stress). Engineering quality 33/36 (3 lỗi môi trường gpgsign đã biết). Blocker VERIFIED: môi trường không có Android SDK/NDK; Android compile/JNI cần `qualification.yml scope=android` (owner approve). Phase 01 VERIFIED: 0/PF-01..08,10,12 (chưa có Android CI, sanitizer, fault-injection bổ sung).
- Phiên 2026-12-06 (branch `feat/product-foundation-phase01`, từ origin/main): thêm `foundation_qualification_test` (fault injection, rollback, persistence cắt/đảo byte, thread owner, benchmark: boot+experience+shutdown ~136 µs, frame ~8 µs, library load ~5 µs). ASan+UBSan và TSan: 84/84 PASS. Sửa test gpgsign ở repo tạm (2 file test). Engineering quality 36/36 OK. dependency_guard exit 0, repository_intelligence exit 0.
- CI run 47664994369: plan/host/governance PASS; android FAIL do runner thiếu `glslangValidator`/`spirv-val` (experience/CMakeLists.txt:45). Đã thêm apt `glslang-tools spirv-tools` vào job android của qualification.yml. Chờ run mới để xác nhận JNI/NDK arm64.
- Chưa VERIFIED: PF-02, PF-04, PF-05, PF-08, PF-09, PF-11 (Android/JNI/Java chờ CI xanh; PF-04/PF-05 chưa có test state/navigation riêng).
- Phiên tiếp theo (2026-12-06, PR #31): CI run 47665360751 tại 4ed89da SUCCESS (host 84/84, android BUILD SUCCESSFUL, governance success). Nghiệm thu nốt PF-02/04/05/08/09/11/13 bằng bằng chứng trên; không đổi source nên không chạy lại CI.
- Kết quả Phase 01: 13/13 PF VERIFIED (nghiệm thu kỹ thuật host + Android build/link). Thiết bị vật lý: NOT RUN, báo cáo riêng.

- Phase 02 (2026-12-06, nhánh feat/product-foundation-phase01): thêm `experience_contract` (chế độ thủ công, nhận diện controller và prompt, IdentityGate với provider tiêm vào), `compute_layout(Mode,...)` tường minh, nối JNI/Java (nativeMode/nativeSetMode/nativeInputSource/nativeTakeHaptic, khóa xoay màn, VIBRATE). Host: 6/6 CTest product PASS; ASan+UBSan product 6/6 PASS; dependency_guard/repository_intelligence exit 0; Engineering quality 36/36 OK.
- Thay đổi hành vi có chủ đích: lần đầu không còn "Explore preview" (vi phạm quyết định 13 không Guest). Cổng POSTLAIN ID khóa Home cho đến khi backend tồn tại. Native `first` luôn true, Java không thể bỏ qua cổng.
- Phase 02 (cập nhật, PR #31): thêm design_tokens, sonic, experience_flow và experience_flow_test; nối frame loop (boot), palette, tip Home, chime Java. Host: 7/7 CTest product PASS; ASan+UBSan product (experience/shell) PASS; dependency_guard exit 0; Engineering quality 36/36 OK.
- Đếm PX (14 mục): VERIFIED 0; IMPLEMENTED 13 (PX-01, 02, 04, 05, 06, 07, 08, 09, 10, 11, 12, 13, 14; device chưa chạy); BLOCKED 1 (PX-03, chờ backend POSTLAIN ID, Phase 04); PENDING 0.
- Giới hạn: không có thiết bị vật lý (NOT RUN); Android JNI/Java chờ CI scope=all; PX-03 giữ BLOCKED, production không bypass, test dùng provider tiêm vào.
- Nghiệm thu Phase 02 (commit 274e107): CI https://github.com/postlainmusic/postlain_launcher/actions/runs/47671112729 SUCCESS (plan, host, android Java/JNI/NDK arm64 build, governance). VERIFIED: 0/14. IMPLEMENTED: 13 (PX-01, 02, 04, 05, 06, 07, 08, 09, 10, 11, 12, 13, 14). BLOCKED: 1 (PX-03, chờ backend POSTLAIN ID, Phase 04). PENDING: 0. Lý do chưa VERIFIED: PX-01/10/11/13 chưa có thiết bị (NOT RUN); PX-04/09/14 chưa nối renderer/JNI với bằng chứng hành vi; PX-05/06/07/08 còn thiếu hero artwork, typography, L1/R1 và L2/R2 theo tracker; PX-02/12 còn thiếu personalization và nối Settings.
- Phase 02 (PR #31, commit tiếp theo): thêm controller_map (ánh xạ phím controller/keyboard), settings_model (Settings Personal = danh sách, Console = rail + chi tiết), route Settings (id 5), lưu a11y qua prefs `a11y`. Host: 8/8 CTest product PASS (thêm postlain_product_experience_settings).
- Chưa VERIFIED: PX-05 chưa có artwork thích ứng; PX-07 typography native-resolution chưa làm; PX-09 chưa nối animation renderer; PX-01/10/11/13 cần thiết bị (NOT RUN). PX-14 tip chưa lưu qua khởi động lại. PX-03 BLOCKED đến Phase 04.

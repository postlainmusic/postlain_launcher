# POSTLAIN LAUNCHER — Tầm nhì 1 sản phẩm

## Đích đến

POSTLAIN LAUNCHER là **hệ sinh thái trải nghiệm native đa nền tảng, Gaming làm trọng tâm, tích hợp Media và Productivity**, hợp nhất trải nghiệm console, launcher thiết bị, thư viện trò chơi đa hệ và các dịch vụ cộng đồng trong một ứng dụng thống nhất. Người dùng có thể khám phá, quản lý và sử dụng các chức năng được hỗ trợ ngay trong POSTLAIN, hạn chế phải chuyển qua nhiều ứng dụng riêng biệt.

## 1. Một trải nghiệm, nhiều thiết bị

- **Máy tính:** Giao diện chính mang cảm giác console, ưu tiên điều khiển từ xa/gamepad, trải nghiệm toàn màn hình và thư viện game.
- **Điện thoại ở chế độ ngang:** Trải nghiệm console tương tự, được điều chỉnh cho phần cứng và màn hình di động.
- **Điện thoại ở chế độ dọc:** Launcher điện thoại dùng hằng ngày, hướng tới khả năng thay thế màn hình Home mặc định khi hệ điều hành cho phép.
- **Đa nền tảng:** Android -> Windows -> macOS -> iOS -> Linux, không làm phiên bản Web/PWA. Android và Windows ra mắt thương mại cùng đợt khi hệ sinh thái phiên bản đầu đạt Quality Gate. Hỗ trợ thực tế tùy hệ điều hành và phần cứng; giữ giá trị sản phẩm đồng nhất bằng cách vận hành thích ứng.

## 2. Thư viện và khả năng tương thích trò chơi đa hệ

- Hướng tới nhận diện, lập chỉ mục, quản lý và khởi chạy trò chơi từ PC và nhiều hệ console, gồm PlayStation, Xbox, Nintendo/Wii và các hệ khác.
- Tích hợp các công nghệ tương thích, giả lập hoặc runtime phù hợp khi khả thi về kỹ thuật, giấy phép và hiệu năng.
- Mục tiêu lâu dài là cho phép người dùng chơi các tựa game được hỗ trợ ngay trong trải nghiệm POSTLAIN, trên điện thoại hoặc PC, không phải tự chuyển đổi qua nhiều giao diện ứng dụng.
- **Nhận diện được tệp không đồng nghĩa chạy được trò chơi.** Mức hỗ trợ phải được xác định riêng theo nền tảng, hệ máy, định dạng, engine và thiết bị; không cam kết chạy mọi game hoặc mọi hệ console.
- Tôn trọng quyền sở hữu trí tuệ, bản quyền trò chơi, firmware và các điều kiện phân phối công nghệ liên quan.

## 3. Cộng đồng và kết nối

- Hướng tới các tính năng bạn bè, nhóm chơi, giao tiếp, trạng thái hoạt động và lời mời tham gia trò chơi.
- Có thể tích hợp dịch vụ bên thứ ba như Discord thông qua API/SDK được cấp phép hoặc phát triển dịch vụ riêng nếu thực sự cần.
- Phạm vi kỹ thuật và hạ tầng giao tiếp cộng đồng còn cần kiểm chứng; người dùng Beta có thể đóng góp ý tưởng và báo lỗi, nhưng việc phát triển Theme vẫn độc quyền đội ngũ POSTLAIN. Cộng đồng không phải tác giả/publisher Theme.

## 4. Nguyên tắc định hướng phát triển

- Xây nền tảng theo từng giai đoạn, ưu tiên trải nghiệm launcher/console và Gaming trước; phát hành thương mại chỉ khi các trải nghiệm đã chốt trong phạm vi V1 hoàn thiện trên Android + Windows theo ma trận hỗ trợ được kiểm chứng.
- Kiến trúc Foundation Core + Core Controller + hybrid module đã thống nhất về hướng. Quyết định kỹ thuật chi tiết được ủy quyền trong giới hạn bản Blueprint; thay đổi logic sản phẩm, UX và thương mại cần xin ý kiến.
- Tận dụng công nghệ hiện có khi hợp lý; tránh tự xây lại những hệ thống lớn nếu chưa có lợi ích rõ ràng.
- Chức năng phụ thuộc phần cứng, hệ điều hành hoặc giấy phép phải được công bố đúng giới hạn thực tế.
- Tài liệu này mô tả **đích đến sản phẩm**, không phải danh sách tính năng đã hoàn thành, lời hứa tương thích hay quy tắc triển khai chi tiết.

## Bản sắc, trải nghiệm và phát hành

- Bản sắc Cinematic First, Immersive Cinematic Minimalism, nguyên bản, anti AI slop, logo P kim loại hiện có phải được giữ nguyên.
- Chỉ POSTLAIN phát triển/phát hành Theme. Default/Free có trải nghiệm cao cấp; các Premium Signature Collections bán riêng với nghệ thuật, chuyển động và âm thanh riêng. Người dùng được tùy chỉnh và đóng góp ý kiến, không xây marketplace Theme cộng đồng.
- Media hợp nhất Cinema/Music, giữ nguyên chất lượng gốc là ưu tiên. Productivity và Creator Intelligence Add-on là phần của hệ sinh thái dự định; mô hình trả phí cụ thể chưa chốt.
- Alpha nội bộ -> Beta chọn lọc -> Beta công khai -> Quality Gate -> phát hành thương mại; cập nhật Stable/Beta/Experimental; người dùng tham gia cải tiến qua phản hồi/ý tưởng.
- Tài liệu chi tiết và trạng thái phê duyệt xem [Master Progress](docs/framework/MASTER_PROGRESS.md). Chưa có code hay benchmark được xác nhận trong repo hiện tại.

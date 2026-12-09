# Home_Smart

Mã nguồn Smart Home trong `main/` sử dụng **ESP32 / ESP-IDF / FreeRTOS**.

Tài liệu MkDocs gồm ba trang tiếng Việt:

- [Kiến trúc tổng quan](docs/index.md)
- [Các tính năng hiện tại](docs/features.md)
- [Kiến trúc chương trình, data flow và máy trạng thái](docs/program-architecture.md)

Chạy tại thư mục gốc:

```powershell
python -m venv .venv-docs
.\.venv-docs\Scripts\python.exe -m pip install -r requirements-docs.txt
.\.venv-docs\Scripts\python.exe -m mkdocs serve
```

Mở http://127.0.0.1:8000. Xuất website tĩnh và kiểm tra cấu hình bằng:

```powershell
.\.venv-docs\Scripts\python.exe -m mkdocs build --strict
```

Kết quả nằm trong `site/`. Tài liệu dựa trên phân tích tĩnh mã nguồn; chưa xác nhận bằng chạy firmware trên phần cứng.

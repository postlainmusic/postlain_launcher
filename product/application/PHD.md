# Native Product Application
- application_context.hpp: owned Product application context.
- application_context.cpp: Application Framework bootstrap, snapshot and checked shutdown.
- bootstrap_test.cpp: bootstrap state and negative-path qualification.
Uses Application Framework ABI 1.2 without duplicating Platform, Controller or Foundation.

- experience_session.hpp/.cpp: owned Application Framework Experience session, borrowed native-surface lifecycle, monotonic generations.

- Product Host destructor performs best-effort checked shutdown without converting failed cleanup into an unconditional process abort.

- Lifecycle admission closes before cleanup; duplicate foreground/background events are idempotent, and accepted Surface generations remain monotonic after rollback.

- content_library.{hpp,cpp}: explicit, bounded (256) user-granted `content://` Library membership with search, Continue Session, versioned escaped serialization and atomic corrupt-input rejection. Removal never touches original content.
- layout.{hpp,cpp}: pure Personal/Console mode, responsive row/column and pagination computation.
- shell_test.cpp: CTest `postlain_product_shell` for the above (host-only evidence; not device PASS).

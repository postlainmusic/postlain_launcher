# Windows local launcher
Development target only. From a Visual Studio x64 developer prompt at repository root run
`cl /std:c++20 /EHsc /utf-8 /I. product/windows/main.cpp /FePOSTLAIN.exe /link /SUBSYSTEM:WINDOWS`.
Run with --self-test to check local path policy and filtering. Insert registers a local executable and Delete removes its reference only. Selection is confirmed before CreateProcessW. The development build has no account, store, updater or distribution trust. Keep it out of commercial channels.

Operations.cs is a local read-only POSTLAIN ALL client. Launch the web repository's sandbox/server.mjs first, use only its ephemeral localhost port and key. No production credentials or payment controls. The Windows qualification workflow builds both targets in isolation and tests the local launcher filter. Physical keyboard, gamepad, account and UX acceptance are separate.

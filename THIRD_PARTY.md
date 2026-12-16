# Third-party credits

- [Kerosene](https://github.com/ACDevkit/Kerosene/tree/ba9169ab45012678344d6495597385c6962bf197) by ACDevkit and contributors, MIT. The camera lifecycle, picking and vehicle bounds queries are adapted from freecam.cpp, spooner.cpp and vehicles.cpp. The import definition is from the same checkout. See [Kerosene's license](third_party/Kerosene-LICENSE).
- [ViceHook SDK](https://github.com/ACDevkit/Kerosene/tree/ba9169ab45012678344d6495597385c6962bf197/sdk/vicehook), copyright Ethan Aldrich, MIT. See [license](third_party/vicehook/LICENSE) and [upstream notices](third_party/vicehook/NOTICE.md). The vendored header subset adds a test-only declaration mode and retains the native wrappers needed for camera work. The upstream notices also describe components of the separate loader, which is not distributed here.
- Native names, identifiers and signatures come from the GTA VI NativeDB from [ScriptHook VI](https://github.com/modpapi/scripthook-vi) at commit 505c54a, via the generated ViceHook SDK wrappers. Licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The wrappers have been reduced to a camera-specific subset. The model and dimensions queries use full-width model keys.

No game assets or game executables are included.

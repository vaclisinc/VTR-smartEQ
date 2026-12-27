## Before Writing/Editing Code

Before you create or modify code **in any way**, you **MUST**:

1. Query the **Context7 MCP server** for up‑to‑date, verified information.
2. If the MCP query returns insufficient data, perform a detailed web search **with citations**.
3. If the web search still lacks clarity, **pause and request clarification**.

### Note About Assumptions

- **NEVER** assume you know how to implement or debug a feature without first researching via Context7 MCP.
**The correct Context7 Library ID for JUCE is /juce-framework/juce_**

---

## Plugin / Application Builds

- **Always** build the JUCE application or plug‑in for the user.
- After every build, **move** the binaries to the correct macOS paths:
  - **AU:** `~/Library/Audio/Plug-Ins/Components/`
  - **VST3:** `~/Library/Audio/Plug-Ins/VST3/`
- Local builds target the host arch only. CI tag builds (`v*`) must produce a universal
  binary (arm64;x86_64) so the plug-in loads on both Apple-silicon and Intel hosts.
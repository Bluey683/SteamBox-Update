# Steam launch arguments

SteamBox now has a small argument-token helper for a future Steam launch flow.

- Arguments are stored as separate tokens, not concatenated into an executable path.
- Parse handles Windows-style quotes and backslash escaping.
- BuildCommandLine quotes the executable and each argument using Windows command-line rules.
- Empty tokens, line breaks, and unmatched quotes are rejected.
- SteamBox does not execute the generated command line. Steam process creation remains disabled until the Steam client and process-launch path are proven compatible with Xbox UWP/AppContainer.

Examples of possible Steam client options (availability and behavior depend on the Steam client build):

- -silent
- -nochatui
- -nofriendsui
- -bigpicture (request Big Picture mode)
- -nocache
- -noverifyfiles

Pass each option as its own token. For options that take a value, pass the value as a separate token where Steam expects that form (for example, -applaunch followed by the app ID).

The parser accepts these tokens, but their behavior and support are not confirmed for every Steam client version. SteamBox does not assume that `-nocache` or `-noverifyfiles` are official or effective options; verify them against the target Steam client before relying on them. This helper does not bypass UWP restrictions.

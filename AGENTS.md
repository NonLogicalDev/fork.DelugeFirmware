# Repository guidance

## Markdown and documentation

- “wrap markdown at 120-ish char size”
  - Wrap prose and list items near 120 characters. Keep links, commands, tables, and other content intact when breaking
    them would make them harder to use.
- “Prefer bullet points when they make the content clearer over dense prose”
  - “Again please use bullet points of arbitrary depth where it helps”
- “If adding new shortcuts or functionality explain it or add a docs/features/<slug>.md with detailed explanation of
  the feature and how to use it from perspective of user”
  - Describe what the player can do, how to use the feature, and any relevant limitations. Link to the guide from the
    layer's commit message when it carries the explanation.
- “Do not paraphrase key instructions”
  - Preserve the operator's important requirements and references when recording or carrying them forward. Clarify
    their practical meaning without weakening or omitting them.

## Layer commit messages

- “match the commit message length to depth and complexity of the layer”
  - Give complex layers the technical context needed to understand their behavior, design, and compatibility. Keep
    simple changes concise. Describe the layer itself instead of repeating details from the development conversation.
- “Ensure all commit-msg are of high quality and conform to **ASD-STE100**”
  - Use the [ASD-STE100 reference](https://www.asd-ste100.org/about.html). Keep subjects specific and preserve the
    technical meaning of the change.
- “Bugfixes should explain in commit messages technical details of the bug and what does the fix do”
  - “Why it happens and what it affects”
  - Explain the cause, affected behavior, and how the fix changes that behavior.
- Omit conversation state and temporary review status from commit messages. Use bullets where they clarify distinct
  points.

## Layer ownership

- Use overlays for new files where practical. Fix defects in the layer that introduced them.
- Place upstream behavior fixes in bugfix layers and shared prerequisites in foundation layers.
- Read `docs/plans/AGENTS.md` before changing the owner plans.

# TDD implementation plan guidance

Each item in the implementation plan's checklist must follow this comprehensive cycle.

1. TDD (Red -> Green -> Refactor) and tidy first principles in @CLAUDE.md
2. Plugin Compilation: After refactoring, ensure the entire plugin compiles successfully with Ninja.
3. Plugin validate: Run the pluginval smoke/stress test using the following command.
`pluginval --strictness high --validate-in-process <plugin>`
Note: Requires pluginval version 0.6.7 or newer.

# Outcome Handling

## On Failure:
- If any test, compilation, or validation step fails, attempt to solve the issue up to three times.
- If the issue persists after three attempts, stop and notify the user for a review or discussion.

## On Success:
- Decide if the completed step requires manual user verification.
- If no user check is needed, commit the changes with a descriptive message.
- If yes, ask the user to test the functionality and report the result before committing.

# AGENTS.md

Guidelines for coding agents contributing to `functional_cpp` (`fcpp`).

## Project Overview

`functional_cpp` is a C++ wrapper around `std::vector`, `std::set`, and `std::map` focused on fluent, functional-style APIs with C++11 as the minimum supported standard (plus C++17+ features and parallel algorithms where supported).

### Build & Test Commands

```bash
# C++11 (default)
cmake -S . -B build
cmake --build build
./build/tests/unit_tests

# C++17
cmake -S . -B build-cpp17 -DCMAKE_CXX_STANDARD=17
cmake --build build-cpp17
./build-cpp17/tests/unit_tests
```

Verify both Debug and Release builds (and `-DFCPP_NO_PRECONDITION_CHECKS` when touching preconditions) whenever relevant to your change.

### Engineering Standards

- **Minimum standard:** Keep core headers compliant with C++11 unless guarded by version/feature checks.
- **Preconditions:** Use `FCPP_PRECONDITION(...)` (not `assert`) for runtime precondition checks so Debug and Release builds behave identically unless `FCPP_NO_PRECONDITION_CHECKS` is defined.
- **Minimal, focused diffs:** Keep changes strictly scoped to the current ticket; preserve unrelated existing comments and formatting.
- **Unit tests required:** Every ticket must add or update unit tests in `tests/` covering the new or fixed behavior and edge cases.
- **Documentation in sync:** Every ticket must update `README.md` and inline header documentation comments whenever behavior, error handling, build steps, or APIs change.

---

## Ticket & Phase Workflow

- **One agent context per ticket:** Address each ticket in a fresh, isolated agent context.
- **Strict dependency order:** Before starting a ticket, check its GitHub `blocked_by` dependencies and parent Phase checklist. **Never start a ticket until all blocking/prerequisite tickets are completed and closed.**
- **Phase tickets:** A parent Phase issue tracks a group of sub-tickets and must remain open until **all** of its linked sub-tickets are successfully closed. Close the Phase issue only after its final sub-ticket is closed.
- **Filing new tickets:** Clearly describe the problem (preferably with a minimal code example comparing **Actual vs. Expected** behavior), link parent/sub-issue and `blocked_by` relationships, and require unit tests and synchronized documentation in the acceptance criteria.

---

## Pull Request, CI & Review Rules

1. **Branch from latest `main`:**
   - Pull the latest `main` before starting work.
   - Create a dedicated feature branch (e.g., `fix/issue-<number>-short-slug` or `feat/issue-<number>-short-slug`). Never push directly to `main`.

2. **Open a Pull Request:**
   - Push the feature branch and open a PR targeting `main`.
   - Include a concise summary of the problem, the changes made, and local verification results.
   - Reference the sub-ticket with `Closes #<ticket-number>` in the PR description (do not put `Closes #<phase-number>` in a sub-ticket PR).

3. **Monitor CI & Auto-Fix Failures:**
   - Wait for all CI checks on the PR to finish.
   - Only the latest workflow run on the PR counts; a previous run cancelled automatically by a newer push is expected and is not a failure to fix.
   - If any CI check fails, inspect the failure logs, fix the root cause, push the fix to the PR branch, and wait for CI to finish again. Repeat until all CI checks pass.

4. **Address PR Review Comments Automatically:**
   - Once CI completes (and whenever new review comments appear), inspect all PR review comments (both inline code comments and top-level review/issue comments).
   - **Critically evaluate every comment — do not blindly accept and implement all suggestions.** Verify whether each comment is technically correct, applicable to the codebase, and aligned with the ticket's goals:
     - **If the comment is valid:** Implement the fix, add or update tests/docs if needed, push to the PR branch, reply directly to the comment summarizing the change, and wait for CI to pass again.
     - **If the comment is incorrect or unwarranted:** Do not apply the change; reply directly to the comment with a clear technical explanation, preferably illustrated with a small code snippet or concrete example showing why the current implementation is correct (or why the suggestion would introduce an issue).
   - Do not leave any review comment unaddressed.

5. **Merge Gate (`LGTM`):**
   - **Never merge a PR automatically** without explicit approval.
   - Wait until all CI checks are green, all review comments are addressed, and the maintainer explicitly replies **`LGTM`**.
   - Once **`LGTM`** is received:
     1. Merge the PR into `main` (and delete the merged feature branch).
     2. Confirm the linked sub-ticket is closed.
     3. If all sub-tickets under the parent Phase ticket are now closed, close the parent Phase ticket as well.
     4. Update local `main` and hand off to the next unblocked ticket in a fresh agent context.

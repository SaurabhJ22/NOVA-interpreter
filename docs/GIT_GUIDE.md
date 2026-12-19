# Manual Git and GitHub guide

Only the owner runs these commands. Use the VS Code Ubuntu WSL terminal. Stop on unexpected results and share only sanitized errors. Never share credentials.

## Check the location first

Change to the project and ask Git which directory it manages, what branch and changes it sees, and which remote servers are connected.

```sh
cd /home/soura/projects/interpreter
git rev-parse --show-toplevel
git status
git remote -v
```

If Git reports no repository, check for existing metadata with `ls -ld .git`. Only if it is absent and there is no parent repository, create a new local history with initial branch main using `git init -b main`. Repeat the checks. If metadata exists but Git cannot read it, stop and investigate permissions. Never remove it.

Expect the exact project path, main with no commits, untracked project files and no remotes. Skip initialization if already initialized. Stop for another root, branch, existing history, unexpected staged files or an existing remote before using the first-commit recipe.

## Create an empty repository

Open [New repository](https://github.com/new), select your account and name it nova-interpreter. Suggested description is “A tree-walk interpreter for Nova built from scratch in C++17.” Public lets anyone read the code. Private limits access to authorized people. Choose your preference. Leave README, license and gitignore unselected so the remote starts empty. Create it and copy the HTTPS URL without credentials.

## First snapshot

Check your author name and email with `git config --get user.name` and `git config --get user.email`. If missing or incorrect, replace the quoted examples below with your chosen author name and email. These settings apply only to this repository. A GitHub no-reply address from your email settings can keep your personal address private.

```sh
git config --local user.name "YOUR NAME"
git config --local user.email "YOUR EMAIL"
```

Stage the explicit project files (select them for the snapshot), inspect the list, then read the proposed content. Press q to leave the viewer.

```sh
git add -- .gitignore AGENTS.md README.md CMakeLists.txt src/main.cpp include/.gitkeep examples/.gitkeep tests/unit/.gitkeep tests/programs/.gitkeep tests/integration/startup.cmake docs/PROJECT_PLAN.md docs/LANGUAGE_SPEC.md docs/ARCHITECTURE.md docs/PROGRESS.md docs/LEARNING_NOTES.md docs/GIT_GUIDE.md
git status
git diff --cached
```

Expect 16 new files. Stop if anything private, generated or unrelated appears. Untracked files do not appear in ordinary git diff. Once reviewed, save the first snapshot locally.

```sh
git commit -m "chore: initialize Nova project structure"
```

Expect a root commit on main and a short identifier. Copy your actual HTTPS URL into the quoted placeholder below before running. Name the destination origin and verify it.

```sh
git remote add origin "REPLACE_WITH_ACTUAL_HTTPS_URL"
git remote -v
```

If both entries match the intended repository, upload main and remember its destination. Check for a clean working tree.

```sh
git push -u origin main
git status
```

Follow the official GitHub sign-in prompt if offered. Refresh GitHub and verify main, the commit message, README and absence of build files. Confirm commit and push in chat.

## Later milestones

Inspect changes with git status and git diff. Stage only reviewed paths, inspect the snapshot, save it with the milestone message and upload to the remembered destination. Replace both placeholders before use.

```sh
git status
git diff
git add -- REVIEWED_PATHS
git diff --cached
git commit -m "MILESTONE MESSAGE"
git push
git status
```

## Common problems

- Identity unknown means set the local name and email above and retry the commit.
- Nothing to commit means check the directory and staged list before retrying.
- Origin already exists means inspect git remote -v and skip adding it if correct.
- Authentication failed means check account access and follow [GitHub authentication guidance](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/about-authentication-to-github). Keep tokens out of URLs and chat.
- Repository missing means verify spelling, account and permissions.
- Rejected push or unexpected history means stop and compare the remote and local history with guidance. Avoid force pushes and resets.

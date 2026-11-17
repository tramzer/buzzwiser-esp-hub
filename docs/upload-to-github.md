# Publish Buzzwiser to GitHub with its history

The prepared `Buzzwiser-GitHub` folder is a Git repository. Its `main` branch opens the checked firmware, and five tags let you open earlier snapshots by name. Each tag points to a commit containing the project files for that version.

## Publish from Terminal

1. Sign in to GitHub and create an empty repository. Choose a name such as `buzzwiser-esp-hub` and your preferred visibility. Leave the README, license, and .gitignore options empty because the local repository already has a history. Copy the new repository's HTTPS URL. [Create a repository](https://github.com/new)
2. On a Mac, open Terminal, type `cd` followed by a space, drag the prepared `Buzzwiser-GitHub` folder into the window, and press Return. If you received `Buzzwiser-GitHub-with-history.zip`, extract it first and use the folder it contains. The hidden `.git` directory holds the history.
3. Run the two commands below. Replace the example URL with the HTTPS URL you copied. The first command saves it under the name `origin`. The second sends the main branch and all five named versions in one push. If Git asks for an HTTPS password, enter a personal access token with write access to this repository. [GitHub's import guide](https://docs.github.com/en/migrations/importing-source-code/using-the-command-line-to-import-source-code/adding-locally-hosted-code-to-github) · [GitHub authentication](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/about-authentication-to-github)

```sh
git remote add origin https://github.com/YOUR-ACCOUNT/buzzwiser-esp-hub.git
git push -u origin main --tags
```

If the destination **already contains commits**, add its URL as `origin` and use the command below for the first push. It adds a branch named `buzzwiser-history` alongside the existing branches. Choose a fresh branch name if that one is already in use.

```sh
git push origin main:refs/heads/buzzwiser-history --tags
```

## Publish with GitHub Desktop

1. Sign in to GitHub Desktop. Choose **File → Add Local Repository**, select the prepared `Buzzwiser-GitHub` folder, and click **Add Repository**. [Add a local repository](https://docs.github.com/en/desktop/adding-and-cloning-repositories/adding-a-repository-from-your-local-computer-to-github-desktop)
2. Click **Publish repository**, choose a name and visibility, and click **Publish Repository**. This creates the remote repository and uploads the current branch with its history. [Publish an existing project](https://docs.github.com/en/desktop/adding-and-cloning-repositories/adding-an-existing-project-to-github-using-github-desktop)
3. To include every version, open Terminal in the same folder and run `git push origin --tags`. This also sends the alternate KiCad settings tag, which is outside the main branch. [Git push options](https://git-scm.com/docs/git-push#Documentation/git-push.txt---tags)

## Find a version

On the GitHub repository page, open **Tags** in the branch selector, or append `/tags` to the repository URL. Select a tag to browse that snapshot. To see exactly what the firmware review changed, append `/compare/rev-a-firmware...rev-a-checked` to the repository URL. [View repository tags](https://docs.github.com/en/repositories/releasing-projects-on-github/viewing-your-repositorys-releases-and-tags)

| Saved version | Git tag | Contents |
| --- | --- | --- |
| Nov 11, 2026, hardware | `rev-a-hardware` | Early routed Revision A project, manufacturing files, and the earlier schematic drawing. |
| Nov 11, 2026, drawing update | `rev-a-as-drawn` | The revised one-sheet KiCad drawing, drawing sheet, and PDF, integrated with the hardware project. |
| Nov 12, 2026, firmware | `rev-a-firmware` | The original project ZIP with the ESP32 sketch and wiring guide. |
| Local copy of the Nov 12 package | `rev-a-local-kicad` | An alternate copy with a different saved KiCad project settings file. |
| Nov 17, 2026, checked firmware | `rev-a-checked` | The corrected sketch, regression tests, and verification reports. |

These commits were created during import from saved project files. The dates in the table identify the source snapshots. The drawing-update snapshot was reconstructed from the earlier full project, the seven-file standalone drawing archive, and the recorded documentation updates. The local-settings tag branches from the original firmware snapshot. On `main`, the only changes after `rev-a-checked` are this publishing guide and its README link. The import follows the project's existing ignore rules for Finder metadata and KiCad session preferences.

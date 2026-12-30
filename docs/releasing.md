# Releasing

A release is made by GitHub Actions from a tag. The file that users download is always called `ps5torent-<version>.elf`.

1. Make sure `main` is green (the workflow **Build**).
2. Write the notes: in `CHANGELOG.md` the heading `## [<version>]` (no date: the date of a release is on its GitHub Releases page) with the
   list of changes under it (this text becomes the notes of the release; `scripts/release-notes.sh <version>` prints it, and the release fails
   if it is empty). Every bullet is one line (no wrapped lines). While the current version has no tag yet, new changes
   are added to its section and `VERSION` stays; it is raised only after the version has been tagged.
3. Set the version in the `VERSION` file (for example `0.1`) and commit both files.
4. Tag the commit with the version itself (no `v` in front) and push the tag:
   ```sh
   git tag 0.1
   git push origin 0.1
   ```
5. Push the tag together with the branch (`git push --atomic origin main 0.1`) or alone: Build skips a branch push whose commit already has a tag, so nothing runs twice. The workflow **Release** then: checks that the tag equals the content of `VERSION` and that the changelog has the notes; builds the payload (the import check is part of the build); and publishes the release with
   `ps5torent-<version>.elf`, `ps5torent-<version>.elf.sha256` and the notes.

The "Releases → latest" link of the README always points to the newest release. Releases are not marked as pre-releases on purpose: GitHub's "latest" ignores pre-releases.

**If the release fails** (a build error, a typo in the tag): fix the problem on `main`, delete the tag (`git push origin :refs/tags/0.1` and `git tag -d 0.1`), delete the
half-made release on the Releases page if it exists, and tag again. Run the **Tests** workflow by hand ("Run workflow", "full") to run the suites; they were written for the original project and are not yet adapted to ps5torent+, so failures are expected.

The `VERSION` file holds the version that is being prepared. Raise it only after the current version has been tagged and published; until then new changes go into the same `CHANGELOG.md` section.

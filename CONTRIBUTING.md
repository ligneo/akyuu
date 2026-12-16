# Contributing to Akyuu

Thanks for helping out! Akyuu is maintained by one person in their free time. These guidelines
keep that sustainable, and make it more likely that your contribution gets merged.

## Reporting bugs

Open an [issue](https://github.com/ligneo/akyuu/issues) and include:

- The version of Akyuu (Help > About Akyuu) and how you installed it
- Your distribution and desktop (e.g. Arch Linux, Hyprland), or your Windows version
- Steps to reproduce, and what you expected instead
- The media player or browser, and the exact file name or window title, if an episode isn't
  recognized
- The relevant part of the [debug log](https://github.com/ligneo/akyuu/wiki/Debug-Mode)

Read the log before posting it, and remove anything you'd rather keep private.

AI-assisted reports are fine, but keep them short and reproduce the problem yourself.

## Opening pull requests

- Discuss anything beyond a small fix in an issue first.
- Make one logical change, without extra features or improvements.
- Explain why the change is needed, and why you chose this approach.
- [Build](https://github.com/ligneo/akyuu/wiki/How-to-Compile) with the tests and no new
  warnings, run the tests, and actually try the change:

  ```sh
  cmake -S . -B build -G Ninja -DAKYUU_BUILD_TESTS=ON
  cmake --build build
  ctest --test-dir build
  ```

- Run `clang-format` with the repository's `.clang-format` on everything you change.
- Changes to the submodules in `deps/` go to their own repositories first.

## Code

- Keep things simple, and look for existing code before writing new code.
- Each commit should build on its own.
- Every source file starts with a license header. Add your own copyright line to a file when you
  make a real change to it, and never remove an existing one.

## Commit messages

One line in the imperative mood, as in the existing history, without prefixes such as `feat:` or
`fix:`:

```
Keep a poster when the reply is not an image
```

## Reviewing pull requests

Reviews are welcome. Build the change, try it, and point out specific problems. "LGTM" or a summary
of the diff doesn't help. If you use AI for a review, say so, and trim it to what matters: a person
will read it.

## License

Akyuu is licensed under the [GNU General Public License v3](LICENSE) or later. By submitting a
contribution, you confirm that you have the right to submit it under this license.

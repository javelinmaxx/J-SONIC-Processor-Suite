# J-SONIC release manifest

[manifest.json](manifest.json) indexes individual plugin archives starting with 0.8.5.
Each plugin, version and platform combination has its own SHA-256 digest, download URL,
plugin repository and commit, and suite commit for the shared framework and DSP.

The original 0.8.5 downloads are hosted by the suite. Their suite commit is the
release tag from before the submodule migration. Each corresponding plugin tag
has an identical source tree. Newer releases record the build checkout per platform.

The suite publisher updates this branch independently of master.

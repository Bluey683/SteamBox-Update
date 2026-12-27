# Build Guide

## Current status

SteamBox-Update is currently in the planning and reconstruction stage. The repository does not yet contain an application source project, solution file, build scripts, or a configured CI workflow.

**There is no working build command or installable package at this stage.** Do not treat this document as a set of instructions for producing an Xbox app.

## Get the repository

Clone the repository:

```bash
git clone https://github.com/Bluey683/SteamBox-Update.git
cd SteamBox-Update
```

## Build environment

The exact development environment has not been selected yet. It will be documented here after the project architecture and Xbox execution model are defined.

The following items still need to be determined:

- Target Xbox environment and supported system versions.
- Application technology and project structure.
- Required Windows SDK and compiler/toolchain versions.
- Required libraries, runtime components, and packaging format.
- Debugging and logging workflow.
- Whether builds will be produced locally, through GitHub Actions, or both.

## Planned build and test workflow

Once the source project is available, this guide will be updated with verified instructions for:

1. Installing the required development tools.
2. Cloning the repository and preparing dependencies.
3. Configuring the build.
4. Building the application and creating its package.
5. Deploying and running it in the supported Xbox environment.
6. Collecting logs and troubleshooting build or runtime failures.

## Important notes

- Steam integration and PC game compatibility are experimental goals, not confirmed features.
- A successful application build will not guarantee that Steam or any particular PC game can run.
- Do not use unofficial binaries or packages as substitutes for verified project releases.

## Contributing build instructions

If you add or change the build system, update this file with the exact tool versions, commands, required environment variables, dependency setup, and expected output artifacts. Keep the instructions aligned with the actual project configuration.

{
  description = "A Nix-flake-based C/C++ development environment";

  inputs.nixpkgs.url = "nixpkgs/nixos-unstable";

  outputs = {
    self,
    nixpkgs,
  }: let
    supportedSystems = ["x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin"];
    forEachSupportedSystem = f:
      nixpkgs.lib.genAttrs supportedSystems (system:
        f {
          pkgs = import nixpkgs {inherit system;};
        });
  in {
    devShells = forEachSupportedSystem ({pkgs}: {
      default =
        pkgs.mkShell.override
        {
          # Override stdenv in order to change compiler:
          # stdenv = pkgs.clangStdenv;
        }
        {
          packages = with pkgs;
            [
              pkg-config
              clang-tools
              cmake
              codespell
              conan
              cppcheck
              doxygen
              gtest
              lcov
              vcpkg
              vcpkg-tool

              glfw
              xorg.libX11
              xorg.libXcursor
              xorg.libXrandr
              xorg.libXi
              xorg.libXinerama
              glew
              libGL
              cglm
              valgrind
              glib
              gvfs
              libepoxy
              cglm
              stb
            ]
            ++ (
              if system == "aarch64-darwin"
              then []
              else [gdb]
            );

          shellHook = ''
            unset GIO_EXTRA_MODULES
            unset GSETTINGS_SCHEMA_DIR
            unset DCONF_PROFILE
          '';
        };
    });
  };
}

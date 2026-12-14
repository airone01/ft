# mkFtPackage: a Nix package for a project built with the shared CMake helpers
# (cmake/Ft.cmake). Available to every perSystem module as an argument:
#
#   perSystem = {mkFtPackage, ...}: {
#     packages.pipex = mkFtPackage {
#       dir = "milestone-2/pipex";
#       description = "...";
#       deps = ["libft" "ft_printf" "get_next_line"];
#       mainProgram = "pipex";
#     };
#   };
#
# The source is the project folder plus cmake/, and the version comes from the
# project's version.txt. Other attributes go to mkDerivation as they are.
{lib, ...}: let
  root = ../.;
in {
  perSystem = {
    config,
    pkgs,
    ...
  }: {
    _module.args.mkFtPackage = {
      # Project folder, from the repository root
      dir,
      description,
      pname ? baseNameOf dir,
      # 42 libraries used, by package name (e.g. "libft")
      deps ? [],
      # Libraries pass their deps on, as their CMake package config finds them
      library ? false,
      nativeBuildInputs ? [],
      buildInputs ? [],
      propagatedBuildInputs ? [],
      cmakeFlags ? [],
      # Runs the project's ctest tests
      doCheck ? false,
      mainProgram ? null,
      platforms ? lib.platforms.linux,
      ...
    } @ args: let
      project = root + "/${dir}";
      versionFile = project + "/version.txt";
      depPackages = map (name: config.packages.${name}) deps;
    in
      pkgs.stdenv.mkDerivation (
        removeAttrs args [
          "dir"
          "description"
          "deps"
          "library"
          "mainProgram"
          "platforms"
        ]
        // {
          inherit pname doCheck;
          version =
            if builtins.pathExists versionFile
            then lib.trim (builtins.readFile versionFile)
            else "0.0.0";

          src = lib.fileset.toSource {
            inherit root;
            fileset = lib.fileset.unions [project (root + "/cmake")];
          };
          cmakeDir = "../${dir}";
          cmakeFlags = [(lib.cmakeBool "BUILD_TESTING" doCheck)] ++ cmakeFlags;

          nativeBuildInputs = [pkgs.cmake] ++ nativeBuildInputs;
          buildInputs = buildInputs ++ lib.optionals (!library) depPackages;
          propagatedBuildInputs =
            propagatedBuildInputs ++ lib.optionals library depPackages;

          meta =
            {
              inherit description platforms;
              maintainers = [lib.maintainers.airone01];
              license = lib.licenses.mit;
            }
            // lib.optionalAttrs (mainProgram != null) {inherit mainProgram;};
        }
      );
  };
}

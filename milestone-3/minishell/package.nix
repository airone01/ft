{
  perSystem = {
    mkFtPackage,
    pkgs,
    ...
  }: {
    packages.minishell = mkFtPackage {
      dir = "milestone-3/minishell";
      description = "A small Bash-like shell";
      deps = ["libft" "ft_printf"];
      nativeBuildInputs = [pkgs.pkg-config];
      buildInputs = [pkgs.readline];
      mainProgram = "minishell";
    };
  };
}

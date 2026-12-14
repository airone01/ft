{
  perSystem = {mkFtPackage, ...}: {
    packages.pipex = mkFtPackage {
      dir = "milestone-2/pipex";
      description = "Runs a shell pipeline: < file1 cmd1 | cmd2 > file2";
      deps = ["libft" "ft_printf" "get_next_line"];
      mainProgram = "pipex";
    };
  };
}

{
  perSystem = {mkFtPackage, ...}: {
    packages.philo = mkFtPackage {
      dir = "milestone-3/philosophers";
      description = "The dining philosophers problem, with threads and mutexes";
      pname = "philo";
      deps = ["libft"];
      mainProgram = "philo";
    };
  };
}

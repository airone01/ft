# Packages for external-tools/, which the flake does not import on its own
{
  perSystem = {mkFtPackage, ...}: {
    packages.philo-viz = mkFtPackage {
      dir = "external-tools/philosophers-visualizer";
      pname = "philo-viz";
      description = "Visualizes the output of philo: ./philo <args> | philo-viz";
      mainProgram = "philo-viz";
    };
  };
}

{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp02 = mkFtPackage {
      dir = "milestone-4/cpp02";
      description = "The exercises of C++ module 02";
    };
  };
}

{
  perSystem = {mkFtPackage, ...}: {
    packages.cpp04 = mkFtPackage {
      dir = "milestone-4/cpp04";
      description = "The exercises of C++ module 04";
    };
  };
}

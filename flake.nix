{
  description = "Fork of the KWin Blur effect for KDE Plasma 6 with additional features (including force blur) and bug fixes";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, ... }@inputs: inputs.utils.lib.eachSystem [
    "x86_64-linux" "aarch64-linux"
  ] (system: let
    pkgs = import nixpkgs {
      inherit system;
    };
  in rec {
    packages = {
      default = pkgs.kdePackages.callPackage ./nix/package.nix { };
      x11 = pkgs.kdePackages.callPackage ./nix/package-x11.nix { };
    };

    devShells.default = pkgs.mkShell {
      inputsFrom = [ packages.default ];
    };

    checks.modules = let
      nixos = self.nixosModules.default { inherit pkgs; };
      home = self.homeModules.default { inherit pkgs; };
      names = packages: map (package: package.pname) packages;
    in
      assert names nixos.environment.systemPackages == [ "kwin-better-blur" ];
      assert names home.home.packages == [ "kwin-better-blur" ];
      assert (self.overlays.default pkgs pkgs) ? kwin-better-blur;
      pkgs.runCommand "kde-blur-modules" { } "touch $out";
  }) // {
    overlays.default = final: prev: {
      kwin-better-blur = final.kdePackages.callPackage ./nix/package.nix { };
    };

    nixosModules.default = { pkgs, ... }: {
      environment.systemPackages = [
        (pkgs.kdePackages.callPackage ./nix/package.nix { })
      ];
    };

    homeModules.default = { pkgs, ... }: {
      home.packages = [
        (pkgs.kdePackages.callPackage ./nix/package.nix { })
      ];
    };
  };
}

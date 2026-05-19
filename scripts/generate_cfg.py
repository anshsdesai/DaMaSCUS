#!/usr/bin/env python3
"""Generate DaMaSCUS configuration files.

This script only writes .cfg files. It does not run DaMaSCUS and it does not
copy results into downstream layouts.

Examples:
  scripts/generate_cfg.py srdm --mchi-MeV 1.0 --sigma-e-cm2 1e-35 --FDMn 2 \
      --srdm-flux-file ../DarkMatterRates/halo_data/srdm/example.txt

  scripts/generate_cfg.py shm --mchi-MeV 500 --sigma-p-cm2 1e-36 --formfactor None
"""

from __future__ import annotations

import argparse
import os
from pathlib import Path

M_E_EV = 5.1099894e5
M_P_EV = 938.27208816e6


def reduced_mass(m1: float, m2: float) -> float:
    return m1 * m2 / (m1 + m2)


def sigma_e_to_sigma_p(sigma_e_cm2: float, mchi_MeV: float) -> float:
    mchi_eV = mchi_MeV * 1.0e6
    mu_e = reduced_mass(mchi_eV, M_E_EV)
    mu_p = reduced_mass(mchi_eV, M_P_EV)
    return sigma_e_cm2 * (mu_p / mu_e) ** 2


def formfactor_from_args(args: argparse.Namespace) -> str:
    if args.formfactor is not None:
        return args.formfactor
    if args.FDMn is None:
        return "None"
    if args.FDMn == 0:
        return "ChargeScreening"
    if args.FDMn == 2:
        return "LightMediator"
    raise ValueError("FDMn must be 0 or 2.")


def sigma_p_from_args(args: argparse.Namespace) -> float:
    if args.sigma_p_cm2 is not None:
        return args.sigma_p_cm2
    if args.sigma_e_cm2 is not None:
        return sigma_e_to_sigma_p(args.sigma_e_cm2, args.mchi_MeV)
    raise ValueError("Pass either --sigma-p-cm2 or --sigma-e-cm2.")


def format_number(value: float) -> str:
    return f"{value:.12g}"


def slug_number(value: float) -> str:
    return f"{value:.3g}".replace("+", "").replace(".", "_")


def default_simid(args: argparse.Namespace, halo_model: str, sigma_p_cm2: float) -> str:
    mass = slug_number(args.mchi_MeV)
    if args.sigma_e_cm2 is not None:
        sigma = f"sigmaE_{slug_number(args.sigma_e_cm2)}"
    else:
        sigma = f"sigmaP_{slug_number(sigma_p_cm2)}"
    fdm = f"fdm{args.FDMn}" if args.FDMn is not None else "ff_" + formfactor_from_args(args)
    prefix = "srdmbeam" if halo_model == "SRDMBeam" else "shm"
    return f"{prefix}_mX_{mass}_MeV_{sigma}_{fdm}"


def output_path(args: argparse.Namespace, simid: str) -> Path:
    if args.output is not None:
        return args.output
    return Path("bin") / f"config_{simid}.cfg"


def date_literal(values: list[int]) -> str:
    return f"[{values[0]:02d},{values[1]:02d},{values[2]}]"


def time_literal(values: list[int]) -> str:
    return f"[{values[0]},{values[1]},{values[2]}]"


def config_text(args: argparse.Namespace, halo_model: str, simid: str, sigma_p_cm2: float) -> str:
    formfactor = formfactor_from_args(args)
    lines = [
        "//DaMaSCUS Configuration File",
        "",
        "//Simulation input parameter",
        f'\tsimID\t\t=\t"{simid}";',
        f"\tinitialruns\t=\t{args.initialruns}L;",
        f"\tsamplesize\t=\t{args.samplesize};",
        f"\tvcutoff\t\t=\t{format_number(args.vcutoff)};",
        f"\trings\t\t=\t{args.rings};",
        "",
        "//Simulation Time:",
        f"\tdate\t\t=\t{date_literal(args.date)};",
        f"\ttime\t\t=\t{time_literal(args.time)};",
        "",
        "//Dark Matter Data",
        "\t//Particle data",
        f"\tmass\t\t=\t{format_number(args.mchi_MeV)};",
        f"\tsigma\t\t=\t{format_number(sigma_p_cm2)};",
        f'\tformfactor\t=\t"{formfactor}";',
        "",
        "\t//DM Halo",
        f'\thalomodel\t=\t"{halo_model}";',
    ]
    if halo_model == "SRDMBeam":
        flux_path = os.path.abspath(args.srdm_flux_file)
        lines.append(f'\tsrdm_flux_file\t=\t"{flux_path}";')
    lines.extend(
        [
            f"\trho\t\t=\t{format_number(args.rho)};",
            "",
            "//Detector depth:",
            f"\tdepth\t\t=\t{format_number(args.depth_m)};",
            "",
            "//Analysis parameter",
            f'\texperiment\t=\t"{args.experiment}";',
            "",
        ]
    )
    return "\n".join(lines)


def simulator_config_arg(path: Path) -> str:
    bin_dir = Path("bin").resolve()
    resolved = path.resolve()
    if resolved.parent == bin_dir:
        return resolved.name
    return str(resolved)


def add_common_options(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--mchi-MeV", type=float, required=True, help="DM mass in MeV.")
    sigma = parser.add_mutually_exclusive_group(required=True)
    sigma.add_argument("--sigma-p-cm2", type=float, default=None, help="DaMaSCUS proton cross section in cm^2.")
    sigma.add_argument("--sigma-e-cm2", type=float, default=None, help="DM-electron cross section in cm^2; converted to sigma_p.")
    ff = parser.add_mutually_exclusive_group()
    ff.add_argument("--formfactor", choices=["None", "HelmApproximation", "ChargeScreening", "LightMediator"], default=None)
    ff.add_argument("--FDMn", type=int, choices=[0, 2], default=None, help="0 -> ChargeScreening, 2 -> LightMediator.")
    parser.add_argument("--sim-id", default=None, help="Simulation ID. Defaults to a parameter-derived ID.")
    parser.add_argument("--output", type=Path, default=None, help="Output config path. Defaults to bin/config_<simID>.cfg.")
    parser.add_argument("--initialruns", type=int, default=10_000_000)
    parser.add_argument("--samplesize", type=int, default=1000)
    parser.add_argument("--vcutoff", type=float, default=1.0, help="Velocity cutoff in cm/sec.")
    parser.add_argument("--rings", type=int, default=36)
    parser.add_argument("--date", type=int, nargs=3, metavar=("DD", "MM", "YYYY"), default=[15, 2, 2016])
    parser.add_argument("--time", type=int, nargs=3, metavar=("HH", "MM", "SS"), default=[0, 0, 0])
    parser.add_argument("--rho", type=float, default=0.3, help="Halo density in GeV/cm^3.")
    parser.add_argument("--depth-m", type=float, default=1400.0)
    parser.add_argument("--experiment", default="None")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Generate DaMaSCUS .cfg files.")
    subparsers = parser.add_subparsers(dest="halo", required=True)

    shm = subparsers.add_parser("shm", help="Generate a Standard Halo Model config.")
    add_common_options(shm)

    srdm = subparsers.add_parser("srdm", help="Generate an SRDMBeam config.")
    add_common_options(srdm)
    srdm.add_argument("--srdm-flux-file", required=True, help="Input SRDM dPhi/dv table.")
    return parser


def main() -> None:
    parser = build_parser()
    args = parser.parse_args()
    halo_model = "SRDMBeam" if args.halo == "srdm" else "SHM"
    sigma_p_cm2 = sigma_p_from_args(args)
    simid = args.sim_id or default_simid(args, halo_model, sigma_p_cm2)
    path = output_path(args, simid)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(config_text(args, halo_model, simid, sigma_p_cm2))

    print(f"Wrote {path}")
    if args.sigma_e_cm2 is not None:
        print(f"Converted sigma_e={args.sigma_e_cm2:.6g} cm^2 to sigma_p={sigma_p_cm2:.6g} cm^2")
    print("Run manually with:")
    print(f"  cd bin && mpirun -n <N> ./DaMaSCUS-Simulator {simulator_config_arg(path)}")
    print(f"  cd bin && mpirun -n <N> ./DaMaSCUS-Analyzer {simid}")


if __name__ == "__main__":
    main()

#!/usr/bin/env bash
#SBATCH --job-name=matmul-mpi
#SBATCH --nodes=1
#SBATCH --ntasks=8
#SBATCH --cpus-per-task=1
#SBATCH --time=00:20:00
#SBATCH --output=mpi-%j.log

set -euo pipefail

cd "${SLURM_SUBMIT_DIR:?Запустите скрипт через sbatch из корня проекта}"
scontrol show hostnames "$SLURM_JOB_NODELIST"
lscpu

export OPENBLAS_NUM_THREADS=1
export OMP_NUM_THREADS=1
launcher_args=(--launcher srun --launcher-arg=--cpu-bind=cores)
if [[ -n ${MPI_SLURM_TYPE:-} ]]; then
    launcher_args+=("--launcher-arg=--mpi=$MPI_SLURM_TYPE")
fi

python3 lab3/scripts/benchmark.py "${launcher_args[@]}" \
    --output "lab3/results/slurm-$SLURM_JOB_ID" "$@"

# Variant definitions for run.sh. Target row: int32 mixed-size small-single/moved, n=1000 and n=100000.
engines=index,index-ordered,brute,sweep,grid,grid-rebuild,b2tree,b2tree-fat
base=(--model=persistent --types=int32 --engines=$engines --scenes=mixed-size)
variant() {
    if [[ $1 == *@* ]]; then  # NAME@TYPE: variant NAME with --types=TYPE
        variant "${1%@*}"; cmd_args=("${cmd_args[@]/--types=int32/--types=${1#*@}}"); return
    fi
    cmd_env=(QT_DIAG=1) cmd_wrap=()
    case $1 in
        # The rule's repeat process (release-db0c820 int32-presolve args).
        cold45) cmd_args=("${base[@]}" --persistent-sizes=1000,100000 --workloads=small-single --modes=moved --rounds=45) ;;
        cold5) cmd_args=("${base[@]}" --persistent-sizes=1000,100000 --workloads=small-single --modes=moved --rounds=5) ;;
        thpoff45) variant cold45; cmd_wrap=(python3 "$here/thp-off.py") ;;
        mmapfix45) variant cold45; cmd_env=(GLIBC_TUNABLES=glibc.malloc.mmap_threshold=33554432) ;;
        hugetlb45) variant cold45; cmd_env=(GLIBC_TUNABLES=glibc.malloc.hugetlb=1) ;;
        # Adds the matrix's n=10^4 block and the static workload before small-single.
        sizes45) cmd_args=("${base[@]}" --persistent-sizes=1000,10000,100000 --workloads=static,small-single --rounds=45) ;;
        # The matrix's whole mixed-size scene (all workloads, modes), 5 rounds.
        scene5) cmd_args=("${base[@]}" --persistent-sizes=1000,10000,100000 --rounds=5) ;;
        scene5h) variant scene5; cmd_env=(GLIBC_TUNABLES=glibc.malloc.hugetlb=1) ;;
        sizes45h) variant sizes45; cmd_env=(GLIBC_TUNABLES=glibc.malloc.hugetlb=1) ;;
        sizes45off) variant sizes45; cmd_wrap=(python3 "$here/thp-off.py") ;;
        # No address-space randomization: fixes the brk start within a 2 MiB page.
        norand45) variant cold45; cmd_wrap=(setarch -R) ;;
        *) echo "unknown variant $1" >&2; return 1 ;;
    esac
}

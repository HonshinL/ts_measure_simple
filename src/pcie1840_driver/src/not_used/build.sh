rebuild=0
echo $0 $*
# if [ $# >= 1 ]; then
rebuild=0
version=last
if [[ "$#" > 0 ]]; then
    rebuild=1
    case $1 in
        [dD])
            version=Debug
            ;;
        [rR])
            version=Release
            ;;
        *)
            echo "usage: ./build.sh r or ./build.sh d"
            exit 0
            ;;
    esac
fi

if [[ "${version}" == "Debug" ]]; then
    echo "Debug version"
elif [[ "${version}" == "Release" ]]; then
    echo "Rlease version"
else
    echo "lasttime version"
fi

if [[ $rebuild == "1" ]]; then
    rm -rf ./build
    mkdir ./build
    cmake -DCMAKE_BUILD_TYPE=${version} -DENABLE_DO_EXHIBITION=1 -S ./ -B ./build
    # cmake -DCMAKE_BUILD_TYPE=${version} -DENABLE_DO_EXHIBITION=0 -S ./ -B ./build
    # cmake -DCMAKE_BUILD_TYPE=${version} -S ./ -B ./build
fi

cd build
make -j 8

cp ../configs/config_ts_grab_infer.yaml ./ 
cp ../configs/config_ts_measure.yaml ./ 

# cp ../configs/1840L_4c_80M_80K_0_0.xml ./
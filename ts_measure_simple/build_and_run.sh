cd build
rm -rf *
cmake -DCMAKE_BUILD_TYPE=Release -S ../src/ddc_driver/ -B .
make -j 8
cp ../src/ddc_driver/src/configs/config_ts_measure.yaml .
sudo ./ts_measure
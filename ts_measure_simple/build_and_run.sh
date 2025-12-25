cd build
rm -rf *

# cpp build
# cmake -DCMAKE_BUILD_TYPE=Release -S ../src/1840_dac_driver/ -B .
# make -j 8
# ros2 build
colcon build --packages-select 1840_dac_driver --cmake-args -DCMAKE_BUILD_TYPE=Release

cp ../src/1840_dac_driver/src/configs/config_ts_measure.yaml .
sudo ./ts_measure
cd build
rm -rf *

# cpp build
# cmake -DCMAKE_BUILD_TYPE=Release -S ../src/pcie1840_driver/ -B .
# make -j 8
# cp ../src/pcie1840_driver/src/configs/config_ts_measure.yaml .
# ./ts_measure

# ros2 build
cd ..
rm -rf install log
colcon build --packages-select pcie1840_driver --cmake-args -DCMAKE_BUILD_TYPE=Release
colcon build --packages-select data_logging_lib --cmake-args -DCMAKE_BUILD_TYPE=Release

cp ./src/pcie1840_driver/src/configs/config_ts_measure.yaml ./install/pcie1840_driver/lib/pcie1840_driver
# sudo ./install/pcie1840_driver/lib/pcie1840_driver/ts_measure

source ./install/setup.bash
ros2 run pcie1840_driver ts_measure
# ros2 run pcie1840_driver ts_measure --ros-args --params-file ./config_ts_measure.yaml

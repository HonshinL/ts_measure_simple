

```
cd build
cmake -DCMAKE_BUILD_TYPE=Release .. -S ./src/ddc_driver/src -B ./build
make -j 8
cp ./src/ddc_driver/src/configs/config_ts_measure.yaml ./build/
./ts_measure
```
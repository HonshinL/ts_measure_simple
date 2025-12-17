

## 20251217
Run on the terminal:
```
make grab
```
Test OK:
```
make grab
sudo jetson_clocks
[sudo] password for cc: 
sudo setcap 'cap_sys_nice=+ep' ./build/ts_measure
./build/ts_measure
Singleton 实例创建
start channel =0, effective channel count =1, effectve clock rate=1.25e+08, sectionlength=1250000, bufferCapacity=250000000
CChannelFile::write(): write 2500000 bytes, spent 0.00266165 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 1
CChannelFile::write(): write 2500000 bytes, spent 0.00258401 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 2
CChannelFile::write(): write 2500000 bytes, spent 0.00251652 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 3
CChannelFile::write(): write 2500000 bytes, spent 0.00239442 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 4
CChannelFile::write(): write 2500000 bytes, spent 0.00244611 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 5
CChannelFile::write(): write 2500000 bytes, spent 0.00252624 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 6
CChannelFile::write(): write 2500000 bytes, spent 0.00248558 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 7
CChannelFile::write(): write 2500000 bytes, spent 0.00245302 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 8
CChannelFile::write(): write 2500000 bytes, spent 0.00247516 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 9
CChannelFile::write(): write 2500000 bytes, spent 0.00240504 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 10
Acuquirement stopping, storing file to disk
Save data to /mnt/data/ts_grab/daqyh_sn000000000_125000000_c1_10000_int16_20251217_105139_900.bin.part0
start channel =0, effective channel count =1, effectve clock rate=1.25e+08, sectionlength=1250000, bufferCapacity=250000000
CChannelFile::write(): write 2500000 bytes, spent 0.00247799 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 1
CChannelFile::write(): write 2500000 bytes, spent 0.00249951 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 2
CChannelFile::write(): write 2500000 bytes, spent 0.00247818 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 3
CChannelFile::write(): write 2500000 bytes, spent 0.00244936 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 4
CChannelFile::write(): write 2500000 bytes, spent 0.00243163 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 5
CChannelFile::write(): write 2500000 bytes, spent 0.00242392 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 6
CChannelFile::write(): write 2500000 bytes, spent 0.00246538 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 7
CChannelFile::write(): write 2500000 bytes, spent 0.00241858 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 8
CChannelFile::write(): write 2500000 bytes, spent 0.00248115 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 9
CChannelFile::write(): write 2500000 bytes, spent 0.00242162 s
Streaming AI is in progress, press Ctrl+C to quit ...
Frame = 10
Acuquirement stopping, storing file to disk
Save data to /mnt/data/ts_grab/daqyh_sn000000000_125000000_c1_10000_int16_20251217_105141_836.bin.part0
```



```
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j 8
cp config_ts_measure.yaml grab_and_infer/build/
./ts_measure
```
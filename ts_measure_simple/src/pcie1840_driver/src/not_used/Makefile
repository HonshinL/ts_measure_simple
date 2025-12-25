
all: build setcap copy

build:
	./build.sh

setcap:
# 	sudo setcap 'cap_sys_nice=+ep' ./build/server_udp
# 	sudo setcap 'cap_sys_nice=+ep' ./build/client_udp
# 	sudo setcap 'cap_sys_nice=+ep' ./build/server_tcp
# 	sudo setcap 'cap_sys_nice=+ep' ./build/client_tcp
	sudo setcap 'cap_sys_nice=+ep' ./build/im_grab_infer
	sudo setcap 'cap_sys_nice=+ep' ./build/ts_grab_infer

copy:
	sudo scp -r ./build/server_udp cc@192.168.138.30:/home/cc/work/grab_and_infer/build/
	sudo scp -r ./build/client_udp cc@192.168.138.30:/home/cc/work/grab_and_infer/build/
	sudo scp -r ./build/server_tcp cc@192.168.138.30:/home/cc/work/grab_and_infer/build/
	sudo scp -r ./build/client_tcp cc@192.168.138.30:/home/cc/work/grab_and_infer/build/

cc2_udp:
	./build/client_udp 127.0.0.1 1024 10000 > ./data/echo_results_udp/echo_$(shell date +'%Y%m%d_%H%M%S').log

cc3_udp:
	./build/client_udp 192.168.138.30 32 10000 > ./data/echo_results_udp/echo_$(shell date +'%Y%m%d_%H%M%S').log

cc3_udp_test:
	./build/client_tcp 192.168.138.30 32 10000 > ./data/echo_results_udp/test.log

cc3_tcp:
	./build/client_tcp 192.168.138.30 32 100000 > ./data/echo_results_tcp/echo_tcp_$(shell date +'%Y%m%d_%H%M%S').log
cc3_tcp_test:
	./build/client_tcp 192.168.138.30 32 10000

ftrace_cc3_tcp:
	sudo -E ./ftrace.sh data/echo_results_tcp/ "./build/client_tcp 192.168.138.30 32 100"

im_grab_infer:
	./build/im_grab_infer > ./data/im_grab_infer/$(shell date +'%Y%m%d_%H%M%S').log


ts_grab_infer:
	cp configs/config_ts_grab_infer.yaml ./build/
	./build/ts_grab_infer

ts_measure:
	sudo jetson_clocks
	cp configs/config_ts_measure.yaml ./build/
	sudo setcap 'cap_sys_nice=+ep' ./build/ts_measure
	./build/ts_measure
# 	nsys profile -o ts_measure -t cuda,nvtx,osrt,cudnn,syscall -w true ./build/ts_measure
# 	./build/ts_measure > ts_measure.log

ts_grab_infer_demo:
	./demo/ts_grab_infer 3 200000 100 0

ts_inference:
	./build/ts_inference

ceju:
	./build/test_cuda_processor /mnt/data/ceju/daqyh_sn000000000_125000000_c1_10000_int16_20251015_173350_275.bin 500 &


test_cuda_compile:
	nvcc -o test_sync_default_stream test_sync_default_stream.cu
	nvcc -o test_async_in_one_stream test_async_in_one_stream.cu
	nvcc -o test_async_multi_stream  test_async_multi_stream.cu

test_cuda:
	./test_sync_default_stream 
	./test_async_in_one_stream
	./test_async_multi_stream

test_nsys_cuda:
	sudo nsys profile -o test_sync_default_stream --trace=cuda,nvtx,osrt,cudnn,syscall -w true ./test_sync_default_stream
	sudo nsys profile -o test_async_in_one_stream --trace=cuda,nvtx,osrt,cudnn,syscall -w true ./test_async_in_one_stream
	sudo nsys profile -o test_async_multi_stream --trace=cuda,nvtx,osrt,cudnn,syscall -w true ./test_async_multi_stream

fp32:
	python ./ts_resource/convert_model.py fp32 /home/cc/work/temp/grab_and_infer/ts_resource/2channel_weixudong/model.onnx

timesnet_fp32:
	python ./ts_resource/convert_model.py fp32 /home/cc/work/temp/grab_and_infer/test_timesnet/model_l1024_c3.onn2yyx

onnx_view:
	python ./ts_resource/onnx_view.py

fft:
	./ceju/test_cuda_processor /mnt/data/ceju/daqyh_sn000000000_125000000_c1_10000_int16_20251107_094024_753.bin 372
	# ./build/test_cuda_processor /mnt/data/ceju/daqyh_sn000000000_125000000_c1_10000_int16_20251107_094024_753.bin 372


grab:
	sudo jetson_clocks
	sudo setcap 'cap_sys_nice=+ep' ./build/ts_measure
	./build/ts_measure


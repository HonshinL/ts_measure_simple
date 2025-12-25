import struct

file_path = "/mnt/data/ts_grab/20250607_232303/0.bin"


with open(file_path, 'rb') as file:
    # Read the entire content of the file
    i = -1
    while(i<80):
        i += 1
        data = file.read(2)
        if(i%4 != 0):
            continue
        a = int.from_bytes(data, byteorder='little', signed=False) # convert to float
        print ((a-32768) * 20.0/65536)
    

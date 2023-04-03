if [ ! -d cpp ]; then
	mkdir cpp
fi
protoc --cpp_out=cpp *.proto
protoc --python_out=../../../ZBin/auto_test/grsim_operate/protos_py grSim_Commands.proto grSim_Packet.proto grSim_Replacement.proto grSimMessage.proto
cd ../../../ZBin/auto_test/grsim_operate/protos_py
python3 change_pb.py



# if [ ! -f python ]; then
# 	mkdir python
# fi
# protoc --python_out=python --cpp_out=cpp *.proto
# touch python/__init__.py


with open("grSim_Packet_pb2.py", "r") as f:
    lines = f.readlines()
    for i in range(len(lines)):
        if "import grSim_Commands_pb2 as grSim__Commands__pb2" in lines[i]:
            lines[i] = "from . " + lines[i]
        if "import grSim_Replacement_pb2 as grSim__Replacement__pb2" in lines[i]:
            lines[i] = "from . " + lines[i]

with open("grSim_Packet_pb2.py", "w") as f:
    f.writelines(lines)
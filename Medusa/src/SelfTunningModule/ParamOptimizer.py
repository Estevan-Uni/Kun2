#!/usr/bin/env python
import socket
import selftunning_param_info_pb2
import threading
import yaml
import Optimizers
from pynput import keyboard

saveResult = True	# True: save best result of current optimization in yaml; False: won't change the yaml file
saveInfo = {}

ONLY_BLUE = False	# only tunning blue side

stopFlag = False

class communicator:
	def __init__(self, rcvPort, initPort, sendPort):
		host = ''
		address = (host,rcvPort)
		initaddress = (host,initPort)
		self.s = socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
		self.s.bind(address)
		self.s.setblocking(False)
		self.inits = socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
		self.inits.bind(initaddress)
		self.inits.setblocking(False)
		self.sendPort = sendPort
		self.rcvMsg = selftunning_param_info_pb2.paramInfo()
		self.paramList = {}
		self.hasUpdate = False
		self.initialized = False

	def initiate(self, optimizer):
		try:
			msg = self.inits.recvfrom(1024)
		except:
			pass
		else:
			initInfo = selftunning_param_info_pb2.paramInfo()
			initInfo.ParseFromString(msg[0])
			print("initial info:")
			print(initInfo)
			env = initInfo.environment
			optimizer[env] = Optimizers.simAnneal(initInfo.param)
			self.initialized = True

	def receive(self):
		try:
			receiveMsg = self.s.recvfrom(1024)
		except:
			self.hasUpdate = False
		else:
			self.rcvMsg.ParseFromString(receiveMsg[0])
			print("got message:")
			print(self.rcvMsg)
			self.env = self.rcvMsg.environment
			params = {}
			for param in self.rcvMsg.param:
				params[param.name] = param.value
			self.paramList[self.env] = params
			self.score = self.rcvMsg.score
			self.hasUpdate = True

	def send(self, message, env):
		sendMsg = selftunning_param_info_pb2.paramInfo()
		for name in dict.keys(message):
			p = sendMsg.param.add()
			p.name = name
			p.value = message[name]
		sendMsg.environment = env
		sendData = sendMsg.SerializeToString()
		# print("send message:")
		# print(sendMsg)
		# self.s.sendto(sendData, ('', 41002))	# to environment control
		self.s.sendto(sendData, ('', self.sendPort))	# to core

class receiveThread (threading.Thread):
	def __init__(self, name, comm, optimizer):
		threading.Thread.__init__(self)
		self.name = name
		self.comm = comm
		self.optimizer = optimizer

	def run(self):
		while True:
			global stopFlag
			if stopFlag:
				print("Manually quit ",self.name)
				break
			self.comm.receive()
			if self.comm.hasUpdate:
				print("--------------------")
				print(self.name, "has update!")
				if process(self.comm, self.optimizer):
					f = open("../SelfTunningResult.yaml", "w+")
					yaml.dump(saveInfo, f)
					f.close()
					break

def process(comm, optimizer):
	testTimes = 5
	print("env:", comm.env)
	print("iter:", optimizer[comm.env].iter, "test ", optimizer[comm.env].testCount, "/", testTimes)
	print("param:", comm.paramList[comm.env])
	print("score:", comm.score)
	newParam, finished = optimizer[comm.env].step(comm.paramList[comm.env], comm.score, testTimes)
	saveInfo[comm.env] = optimizer[comm.env].bestParam
	comm.send(newParam, comm.env)
	return finished

def keyHandler(key):
	if key == keyboard.Key.esc:
		if saveResult:
			print("saving results before quitting")
			f = open("../SelfTunningResult.yaml", "w+")
			yaml.dump(saveInfo, f)
			f.close()
			print("results saved!!!")
		else:
			print("quit without saving")
			print("please set saveResult to True if you want to save results")
		global stopFlag
		stopFlag = True
		return False

if __name__ == "__main__":
	comm2Blue = communicator(1050,1055,1060)
	comm2Yellow = communicator(1053,1057,1065)
	optimizerB = {}
	optimizerY = {}
	print("waiting for initialization")
	if ONLY_BLUE:
		while not comm2Blue.initialized:
			comm2Blue.initiate(optimizerB)
		print("initialize complete!")
	else:
		while not (comm2Blue.initialized and comm2Yellow.initialized):
			if not comm2Blue.initialized:
				comm2Blue.initiate(optimizerB)
				if comm2Blue.initialized:
					print("Blue Initialized!")
			if not comm2Yellow.initialized:
				comm2Yellow.initiate(optimizerY)
				if comm2Yellow.initialized:
					print("Yellow Initialized!")
		print("Initialize complete! Optimization starting!")
		print("You can manually end optimization by pressing esc")
	try:
		f = open("../SelfTunningResult.yaml", "r")
	except:
		f = open("../SelfTunningResult.yaml", "w+")
		f.close()
		for env in dict.keys(comm2Blue.paramList):
			saveInfo[env] = comm2Blue.paramList[env]
		for env in dict.keys(comm2Yellow.paramList):
			saveInfo[env] = comm2Yellow.paramList[env]
	else:
		saveInfo = yaml.load(f, Loader=yaml.FullLoader)
		f.close()
	listener = keyboard.Listener(on_release=keyHandler)
	listener.start()
	blueThread = receiveThread("blue", comm2Blue, optimizerB)
	yellowThread = receiveThread("yellow", comm2Yellow, optimizerY)
	blueThread.start()
	yellowThread.start()
	blueThread.join()
	yellowThread.join()
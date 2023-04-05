import math
import random

class optimizer:
	def __init__(self, params):
		self.paraminfo = {}
		self.lastParam = {}
		self.lastScore = -99999
		self.bestParam = {}
		self.bestScore = -99999
		self.testCount = 1
		self.testScore = 0
		for i in range(len(params)):
			self.paraminfo[params[i].name] = {"initValue":params[i].value, "lowerLimit":params[i].lowerlimit, "upperLimit":params[i].upperlimit}
			self.lastParam[params[i].name] = params[i].value
		self.bestParam = dict(self.lastParam)

	def step(self, param, score, testTimes):
		if self.testCount < testTimes:
			self.testCount += 1
			self.testScore += score
			return param, False
		else:
			self.testScore += score
			self.testScore /= testTimes
			print("final score:")
			print(self.testScore)
			if self.testScore > self.bestScore:
				self.bestScore = self.testScore
				self.bestParam = param
			results, finished = self.run(param)
			self.lastParam = results
			self.lastScore = self.testScore
			# end of one test, reset test results
			self.testCount = 1
			self.testScore = 0
			return results, finished
 
	'''
	you have to overload this function in specific optimizer!!!
	param: dictionary of param:value
	return: dictionary, bool
			param:value, whether or not the optimization is finished
	'''
	def run(self, param):
		print("please define optimization method!!!")
		return param, False

class simAnneal(optimizer):
	def __init__(self, params, maxT=1000, minT=10, dT=0.99, maxIter=500):
		super(simAnneal, self).__init__(params)
		self.maxT = maxT
		self.T = maxT
		self.minT = minT
		self.dT = dT
		self.iter = 1
		self.maxIter = maxIter

	def run(self, param):
		# end of iterations
		if self.T < self.minT or self.iter > self.maxIter:
			return param, True
		# normal iteration
		if self.testScore > self.lastScore:
			choice = param
		else:
			p = math.exp((self.testScore - self.lastScore) / self.T)
			if p > random.random():
				choice = param
			else:
				choice = self.lastParam
		results = {}
		for name in dict.keys(param):
			value = choice[name]
			l = self.paraminfo[name]["lowerLimit"]
			h = self.paraminfo[name]["upperLimit"]
			rndChange = random.uniform(l - value, h - value) * self.T / self.maxT
			results[name] = value + rndChange
		self.T *= self.dT
		self.iter += 1

		return results, False

# class simAnneal:
# 	def __init__(self, params, maxT=1000, minT=10, dT=0.99, maxIter=500):
# 		# self.paraminfo = {}
# 		self.maxT = maxT
# 		self.T = maxT
# 		self.minT = minT
# 		self.dT = dT
# 		self.iter = 1
# 		self.maxIter = maxIter
		# self.lastParam = {}
		# self.lastScore = -99999
		# self.bestParam = {}
		# self.bestScore = -99999
		# self.testCount = 1
		# self.testScore = 0
		# for i in range(len(params)):
		# 	self.paraminfo[params[i].name] = [params[i].value, params[i].lowerlimit, params[i].upperlimit]
		# 	self.lastParam[params[i].name] = params[i].value
		# self.bestParam = dict(self.lastParam)

	# def step(self, param, score, testTimes):
	# 	# end of iteration
	# 	if self.T < self.minT or self.iter > self.maxIter:
	# 		return param, True
	# 	# new feature 2023/1/31: test one param multiple times
	# 	if self.testCount < testTimes:
	# 		self.testCount += 1
	# 		self.testScore += score
	# 		return param, False
	# 	else:
	# 		self.testScore += score
	# 		self.testScore /= testTimes
	# 		print("final score:")
	# 		print(self.testScore)
	# 		if self.testScore > self.bestScore:
	# 			self.bestScore = self.testScore
	# 			self.bestParam = param
	# 		# info = list(param)
	# 		# info.append(self.testScore)
	# 		# saveInfo.append(info)
	# 	# normal iteration
	# 	choice = param
	# 	if self.testScore > self.lastScore:
	# 		self.lastParam = param
	# 		self.lastScore = score
	# 	else:
	# 		p = math.exp((self.testScore - self.lastScore) / self.T)
	# 		if p > random.random():
	# 			self.lastParam = param
	# 			self.lastScore = self.testScore
	# 		else:
	# 			choice = self.lastParam
	# 	results = {}
	# 	for name in dict.keys(param):
	# 		value = choice[name]
	# 		l = self.paraminfo[name][1]
	# 		h = self.paraminfo[name][2]
	# 		rndChange = random.uniform(l - value, h - value) * self.T / self.maxT
	# 		results[name] = value + rndChange
	# 	# end of one test, reset test results
	# 	self.testCount = 1
	# 	self.testScore = 0
	# 	# for overall algorithm, finish one iteration
	# 	self.T *= self.dT
	# 	self.iter += 1

	# 	return results, False
#pragma once

/*
 * concurrencyUtils.hpp
 *
 *  Created on: Aug 6, 2017
 *      Author: nick
 */


#include "njhcpp/common.h"

#include <thread>
#include <functional>
#include <mutex>
#include <exception>
#include <vector>

namespace njh {
namespace concurrent {

/**@brief Keeps the first exception thrown by any of a set of threads so it can be rethrown once they've all been joined
 *
 * An exception that escapes a std::thread calls std::terminate, which aborts the whole program (SIGABRT, exit 134) with no
 * chance for the caller to catch it, so the threads run their work through run() and the caller calls rethrowIfThrown() after joining
 */
class FirstThreadException {
	std::mutex mut_;
	std::exception_ptr first_;
public:
	/**@brief run func(args...), keeping the exception if it throws and it's the first one thrown
	 *
	 */
	template<typename FUNC, typename ... ARGS>
	void run(FUNC & func, ARGS &... args) noexcept {
		try {
			func(args...);
		} catch (...) {
			std::lock_guard<std::mutex> lock(mut_);
			if (!first_) {
				first_ = std::current_exception();
			}
		}
	}

	/**@brief rethrow the first exception kept by run(), only call once all the threads have been joined
	 *
	 */
	void rethrowIfThrown() {
		if (first_) {
			std::rethrow_exception(first_);
		}
	}
};

/**@brief Join all threads in the threads vectors, could throw if a thread isn't joinable
 *
 * @param threads a vector of threads objects, all should be joinable
 */
inline void joinAllThreads(std::vector<std::thread> & threads){
	for_each(threads, std::mem_fn(&std::thread::join));
}

/**@brief Join all joinable threads
 *
 * @param threads a vector of thread objects to join, will be checked for joinable first
 */
inline void joinAllJoinableThreads(std::vector<std::thread> & threads){
	for_each(threads, [](std::thread & t ){
		if(t.joinable()){
			t.join();
		}
	});
}

/**@brief Detach all threads in the threads vector, could throw if a thread isn't joinable
 *
 * @param threads a vector of threads objects, all should be joinable
 */
inline void detachAllThreads(std::vector<std::thread> & threads){
	for_each(threads, std::mem_fn(&std::thread::detach));
}

/**@brief Detach all joinable threads in the threads vector
 *
 * @param threads a vector of thread objects to join, will be checked for joinable first
 */
inline void detachAllJoinableThreads(std::vector<std::thread> & threads){
	for_each(threads, [](std::thread & t ){
		if(t.joinable()){
			t.detach();
		}
	});
}


/**@brief Run a function that takes no arguments and returns nothing over a number of threads
 *
 * Each thread runs its own copy of func. If any thread throws, the other threads still run to completion and then the
 * first exception thrown is rethrown here, in the calling thread
 *
 * @param func the fuction object to run, pass by reference in case it has object references that need to be updated
 * @param numThreads the number of threads to use
 */
inline void runVoidFunctionThreaded(std::function<void()> & func,
		uint32_t numThreads) {
	if (numThreads <= 1) {
		func();
	} else {
		FirstThreadException threadException;
		std::vector<std::thread> threads;
		try {
			for (uint32_t t = 0; t < numThreads; ++t) {
				threads.emplace_back([func, &threadException]() {
					threadException.run(func);
				});
			}
		} catch (...) {
			//couldn't start a thread, the ones already started have to be joined before leaving
			joinAllThreads(threads);
			throw;
		}
		joinAllThreads(threads);
		threadException.rethrowIfThrown();
	}
}

/**@brief run a function that takes arguments
 *
 * If any thread throws, the other threads still run to completion and then the first exception thrown is rethrown here,
 * in the calling thread
 *
 * @param func the function object
 * @param numThreads the number of threads to use
 * @param args the arguments to the function
 */
template<typename ... T>
void runFunctionWtihConstRefArgsThreaded(std::function<void(const T&...)> & func,
		uint32_t numThreads, const T&... args) {
	if (numThreads <= 1) {
		func(args...);
	} else {
		FirstThreadException threadException;
		std::vector<std::thread> threads;
		try {
			for (uint32_t t = 0; t < numThreads; ++t) {
				threads.emplace_back([func, &threadException, &args...]() {
					threadException.run(func, args...);
				});
			}
		} catch (...) {
			//couldn't start a thread, the ones already started have to be joined before leaving
			joinAllThreads(threads);
			throw;
		}
		joinAllThreads(threads);
		threadException.rethrowIfThrown();
	}
}




} // namespace concurrent
} // namespace njh



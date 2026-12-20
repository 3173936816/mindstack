import os
from optparse import OptionParser
import shutil
import platform


git_packages = [
	# git_url, folder_name, cmake_options[optional], header_only[optional]
	["https://github.com/nlohmann/json.git", "nlohmann", "-DJSON_BuildTests=OFF"],
	["https://github.com/3173936816/lcy.git", "lcy", "-DLCY_BUILD_TESTS=OFF"],
	["https://github.com/kainjow/Mustache.git", "mustache", "", True],
	["https://github.com/mariusbancila/croncpp.git", "croncpp", "", True],
	["https://github.com/pboettch/json-schema-validator.git", "json-schema-validator", "-DJSON_VALIDATOR_BUILD_TESTS=OFF -DJSON_VALIDATOR_BUILD_EXAMPLES=OFF"],
	["https://github.com/curl/curl.git", "curl", "-DBUILD_SHARED_LIBS=OFF -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DCURL_USE_OPENSSL=ON -DCURL_USE_LIBPSL=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_LIBIDN2=OFF -DCURL_USE_LIBSSH2=OFF"],
]


def package_already_in_sys(package_name) :
	sys_include_dirs = ["/usr/include", "/usr/local/include"]

	for include_dir in sys_include_dirs :
		if os.path.exists("{0}/{1}".format(include_dir, package_name)):
			return True
	return False


if __name__ == "__main__":
	os.makedirs("sources",exist_ok=True)
	os.makedirs("builds", exist_ok=True)
	os.makedirs("packages", exist_ok=True)

	for package in git_packages:
		if package_already_in_sys(package[1]):
			continue

		if not os.path.exists("./sources/{0}".format(package[1])):
			os.system("git clone --depth 1 {0} ./sources/{1}".format(package[0], package[1]))

		header_only = len(package) > 3 and package[3]

		if header_only:
			include_dir = "./packages/include/{0}".format(package[1])
			source_dir = "./sources/{0}".format(package[1])
			os.makedirs(include_dir, exist_ok=True)

			for root, dirs, files in os.walk(source_dir):
				if ".git" in dirs:
					dirs.remove(".git")

				for name in files:
					if name.endswith(".h") or name.endswith(".hpp") or name.endswith(".inl"):
						shutil.copy(
							os.path.join(root, name),
							os.path.join(include_dir, name))

			continue

		cmake_build_flags = ""
		if len(package) > 2:
			cmake_build_flags = package[2]

		os.makedirs("./builds/{0}".format(package[1]), exist_ok=True)
		os.system("cmake ./sources/{0} -B ./builds/{0}  -DCMAKE_PREFIX_PATH=./packages -DCMAKE_INSTALL_PREFIX=./packages {1}".format(package[1], cmake_build_flags))
		os.system("cmake --build ./builds/{0}  --parallel 8 --target install".format(package[1]))
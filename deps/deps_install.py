import os
from optparse import OptionParser
import re
import shutil
import platform


curl_min_version_num = 0x075400


git_packages = [
	# git_url, folder_name, cmake_options[optional], header_only[optional], git_ref[optional], parallel[optional]
	["https://github.com/nlohmann/json.git", "nlohmann", "-DJSON_BuildTests=OFF"],
	["https://github.com/3173936816/lcy.git", "lcy", "-DLCY_BUILD_TESTS=OFF"],
	["https://github.com/kainjow/Mustache.git", "mustache", "", True],
	["https://github.com/mariusbancila/croncpp.git", "croncpp", "", True],
	["https://github.com/pboettch/json-schema-validator.git", "json-schema-validator", "-DJSON_VALIDATOR_BUILD_TESTS=OFF -DJSON_VALIDATOR_BUILD_EXAMPLES=OFF"],
	["https://github.com/curl/curl.git", "curl", "-DBUILD_SHARED_LIBS=OFF -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DCURL_USE_OPENSSL=ON -DCURL_USE_LIBPSL=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_LIBIDN2=OFF -DCURL_USE_LIBSSH2=OFF", False, "curl-8_24_0"],
	["https://github.com/mariadb-corporation/mariadb-connector-c.git", "mariadb-connector-c", "-DWITH_UNIT_TESTS=OFF -DWITH_SSL=OPENSSL -DWITH_CURL=OFF -DCMAKE_BUILD_TYPE=Release -DCLIENT_PLUGIN_CACHING_SHA2_PASSWORD=STATIC -DCLIENT_PLUGIN_SHA256_PASSWORD=STATIC", False, "v3.4.9"],
	["https://github.com/redis/hiredis.git", "hiredis", "-DDISABLE_TESTS=ON -DENABLE_SSL=ON", False, "v1.5.1"],
]

def curl_version_num(include_root):
	curlver = os.path.join(include_root, "curl", "curlver.h")

	if not os.path.exists(curlver):
		return 0

	with open(curlver, "r", encoding="utf-8", errors="ignore") as stream:
		content = stream.read()

	match = re.search(r"#define\s+LIBCURL_VERSION_NUM\s+0x([0-9A-Fa-f]+)", content)

	if match is None:
		return 0

	return int(match.group(1), 16)


def package_already_in_sys(package) :
	sys_include_dirs = ["/usr/include", "/usr/local/include"]

	if package[1] == "curl":
		for include_dir in sys_include_dirs :
			if curl_version_num(include_dir) >= curl_min_version_num:
				return True
		return False

	for include_dir in sys_include_dirs :
		if os.path.exists("{0}/{1}".format(include_dir, package[1])):
			return True
	return False


if __name__ == "__main__":
	os.makedirs("sources",exist_ok=True)
	os.makedirs("builds", exist_ok=True)
	os.makedirs("packages", exist_ok=True)

	for package in git_packages:
		if package_already_in_sys(package):
			continue

		git_ref = package[4] if len(package) > 4 else ""
		source_dir = "./sources/{0}".format(package[1])

		if not os.path.exists(source_dir):
			if git_ref:
				os.system("git clone --depth 1 --branch {0} {1} {2}".format(git_ref, package[0], source_dir))
			else:
				os.system("git clone --depth 1 {0} {1}".format(package[0], source_dir))

		if package[1] == "curl":
			include_root = os.path.join(source_dir, "include")

			if curl_version_num(include_root) <= curl_min_version_num:
				os.system("git -C {0} fetch --depth 1 origin {1} && git -C {0} checkout FETCH_HEAD".format(source_dir, git_ref))

			if curl_version_num(include_root) <= curl_min_version_num:
				raise RuntimeError("curl version must be greater than 7.84.0")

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
		parallel = package[5] if len(package) > 5 else 8

		os.system("cmake ./sources/{0} -B ./builds/{0}  -DCMAKE_PREFIX_PATH=./packages -DCMAKE_INSTALL_PREFIX=./packages {1}".format(package[1], cmake_build_flags))
		os.system("cmake --build ./builds/{0}  --parallel {1} --target install".format(package[1], parallel))
import json
import re
import os

def validate_email(email):
    pattern = r'^[\w\.-]+@[\w\.-]+\.\w+$'
    return re.match(pattern, email) is not None

def validate_url(url):
    print(url)
    pattern = r'^https?://(?:www\.)?github\.com/(?:orgs/[\w-]+/projects/\d+|users/[\w-]+/projects/\d+|[\w-]+/[\w-]+)/?$'
    return re.match(pattern, url) is not None

def validate_json(json_data):
    try:
        data = json.loads(json_data)

        # Validate team name
        if not data['team']['name']:
            print("Team name is missing")
            return False

        # Validate team members
        members = data['team']['members']
        if len(members) != 2:
            print("There should be exactly 2 team members")
            return False

        for member in members:
            if not member['name'] or not member['email'] or not member['pid'] or not member['os']:
                print("Team member information is missing")
                return False
            if not validate_email(member['email']):
                print("Invalid email")
                return False

        # Validate project URL
        project_url = data['project']['github_project_url']
        if not project_url or not validate_url(project_url):
            print("Invalid project URL")
            return False

        return True

    except (json.JSONDecodeError, KeyError):
        print("Invalid JSON format")
        return False

# Read JSON from file
json_file_path = '../Github_Project.json'

if not os.path.exists(json_file_path):
    print("JSON file not found.")
    exit(1)

with open(json_file_path, 'r') as file:
    json_data = file.read()

# Validate JSON
if validate_json(json_data):
    print("JSON is valid")
    exit(0)
else:
    print("JSON is invalid")
    exit(1)
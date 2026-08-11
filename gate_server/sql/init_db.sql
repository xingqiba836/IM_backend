CREATE DATABASE IF NOT EXISTS im_db DEFAULT CHARACTER SET utf8mb4;
USE im_db;

CREATE TABLE IF NOT EXISTS `user` (
    `uid` INT NOT NULL PRIMARY KEY,
    `name` VARCHAR(255) NOT NULL UNIQUE,
    `email` VARCHAR(255) NOT NULL UNIQUE,
    `pwd` VARCHAR(255) NOT NULL,
    `nick` VARCHAR(255) NOT NULL DEFAULT '',
    `desc` VARCHAR(1024) NOT NULL DEFAULT '',
    `sex` INT NOT NULL DEFAULT 0,
    `icon` VARCHAR(1024) NOT NULL DEFAULT ':/res/head_1.jpg'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `user_id` (
    `id` INT NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `friend_apply` (
    `id` INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    `from_uid` INT NOT NULL,
    `to_uid` INT NOT NULL,
    `status` INT NOT NULL DEFAULT 0,
    UNIQUE KEY `uk_from_to` (`from_uid`, `to_uid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `friend` (
    `id` INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    `self_id` INT NOT NULL,
    `friend_id` INT NOT NULL,
    `back` VARCHAR(255) NOT NULL DEFAULT '',
    UNIQUE KEY `uk_self_friend` (`self_id`, `friend_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT IGNORE INTO `user_id` (`id`) VALUES (1000);

DROP PROCEDURE IF EXISTS `reg_user`;

DELIMITER $$
CREATE PROCEDURE `reg_user`(
    IN `new_name` VARCHAR(255),
    IN `new_email` VARCHAR(255),
    IN `new_pwd` VARCHAR(255),
    OUT `result` INT)
BEGIN
    DECLARE EXIT HANDLER FOR SQLEXCEPTION
    BEGIN
        ROLLBACK;
        SET result = -1;
    END;

    START TRANSACTION;

    IF EXISTS (SELECT 1 FROM `user` WHERE `name` = new_name) THEN
        SET result = 0;
        COMMIT;
    ELSEIF EXISTS (SELECT 1 FROM `user` WHERE `email` = new_email) THEN
        SET result = 0;
        COMMIT;
    ELSE
        UPDATE `user_id` SET `id` = `id` + 1;
        SELECT `id` INTO @new_id FROM `user_id`;
        INSERT INTO `user` (`uid`, `name`, `email`, `pwd`, `nick`)
            VALUES (@new_id, new_name, new_email, new_pwd, new_name);
        SET result = @new_id;
        COMMIT;
    END IF;
END$$
DELIMITER ;
